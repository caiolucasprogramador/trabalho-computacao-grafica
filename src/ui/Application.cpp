#include "ui/Application.h"

#include "transform/Quaternion.h"
#include "ui/PixelFont.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

const float PI = 3.14159265f;

// Limita um canal de cor a [0, 1] (o kd com textura pode passar de 1).
static float limitar(float x) {
    if (x < 0.0f) return 0.0f;
    if (x > 1.0f) return 1.0f;
    return x;
}

Application::Application(int size) : size_(size) {
    if (size < 100) {
        throw std::invalid_argument("Application: a imagem é pequena demais para o painel");
    }
    for (std::size_t i = 0; i < scene_.objects().size(); ++i) {
        picker_.add(scene_.objects()[i], scene_.names()[i]);
    }
    fieldTexts_[static_cast<int>(EditTab::Move)] = {"", "", ""};
    // Giro: eixo y, 15 graus; os três últimos são o ponto fixo (vazio = o centro).
    fieldTexts_[static_cast<int>(EditTab::Rotate)] = {"0", "1", "0", "15", "", "", ""};
    fieldTexts_[static_cast<int>(EditTab::Scale)] = {"1", "1", "1", "", "", ""};
    fieldTexts_[static_cast<int>(EditTab::Shear)] = {"0", "0", "0", "0", "0", "0", "", "", ""};
    // Espelho: ponto do plano (vazio = o centro) e a normal (1, 0, 0).
    fieldTexts_[static_cast<int>(EditTab::Mirror)] = {"", "", "", "1", "0", "0"};
    // Câmera: 14 campos (Eye, At, Up, d e janela); vazios = mostram a câmera atual.
    fieldTexts_[static_cast<int>(EditTab::Camera)] = std::vector<std::string>(14, "");
    if (scene_.lightCount() > 0) {
        selectLight(0);
    }
}

// Um número com 2 casas, para os campos de texto.
static std::string formatField(float value) {
    std::ostringstream text;
    text << std::fixed << std::setprecision(2) << value;
    return text.str();
}

const Image& Application::frame(const MoveInput& input, float seconds) {
    const float dt = std::min(seconds, kMaxFrameSeconds);  // um quadro lento não vira um salto
    // Digitando num campo, as teclas não andam nem giram a câmera.
    const MoveInput keys = focus_ >= 0 ? MoveInput() : input;
    if (keys.turning()) {
        const float yaw = ((keys.turnRight ? 1.0f : 0.0f) - (keys.turnLeft ? 1.0f : 0.0f)) *
                          kTurnSpeed * dt;
        const float pitch = ((keys.turnUp ? 1.0f : 0.0f) - (keys.turnDown ? 1.0f : 0.0f)) *
                            kTurnSpeed * dt;
        if (ObserverController::look(view_.camera(), yaw, pitch)) {
            dirty_ = true;
        }
    }
    const bool moving = keys.any() || lookingNow_;
    lookingNow_ = false;
    if (toastSeconds_ > 0.0f) {
        toastSeconds_ -= dt;
        if (toastSeconds_ <= 0.0f) {
            toast_.clear();
            composeNeeded_ = true;  // a mensagem some
        }
    }
    if (observer_.update(view_.camera(), keys, dt)) {
        dirty_ = true;
    }

    // Imagem grosseira enquanto anda (ou logo depois de mexer num objeto);
    // ao parar, uma passada completa.
    const bool needsFinal = lastWasCoarse_ && !moving && !quickRender_;
    if (dirty_ || needsFinal || render_.pixels.empty()) {
        const bool coarse = moving || quickRender_;
        render_ = Renderer::render(scene_, view_.camera(), size_, size_,
                                   coarse ? kMovingStep : 1, &hitObjects_);
        lastWasCoarse_ = coarse;
        dirty_ = false;  // andando, o observador volta a marcar; parado, a imagem final está pronta
        quickRender_ = false;
        composeNeeded_ = true;
    }

    if (composeNeeded_ || image_.pixels.empty()) {
        compose();
        composeNeeded_ = false;
    }
    return image_;
}

void Application::compose() {
    // 1) Uma cópia da cena, para desenhar por cima sem estragar a imagem renderizada.
    Image cena = render_;

    // 2) Contorno amarelo do que está selecionado: um pixel é borda se ele mostra
    //    uma peça selecionada e algum vizinho (até 2 pixels para os lados, para cima
    //    ou para baixo) mostra outra coisa (outro objeto ou o céu).
    const std::vector<int> editados = editedObjects();
    if (!editados.empty() && hitObjects_.size() == cena.pixels.size() / 3) {
        // marcado[i] diz se o pixel i mostra uma peça selecionada.
        std::vector<bool> marcado(hitObjects_.size(), false);
        for (std::size_t i = 0; i < hitObjects_.size(); i++) {
            for (int k = 0; k < (int)editados.size(); k++) {
                if (hitObjects_[i] == scene_.objects()[editados[k]]) {
                    marcado[i] = true;
                }
            }
        }
        const unsigned char amarelo[3] = {255, 225, 0};
        const int vizinhos[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1},
                                    {2, 0}, {-2, 0}, {0, 2}, {0, -2}};
        for (int y = 0; y < size_; y++) {
            for (int x = 0; x < size_; x++) {
                if (!marcado[y * size_ + x]) {
                    continue;
                }
                bool borda = false;
                for (int k = 0; k < 8; k++) {
                    int nx = x + vizinhos[k][0];
                    int ny = y + vizinhos[k][1];
                    if (nx < 0 || ny < 0 || nx >= size_ || ny >= size_ ||
                        !marcado[ny * size_ + nx]) {
                        borda = true;
                    }
                }
                if (borda) {
                    int i = (y * size_ + x) * 3;
                    cena.pixels[i] = amarelo[0];
                    cena.pixels[i + 1] = amarelo[1];
                    cena.pixels[i + 2] = amarelo[2];
                }
            }
        }
    }

    // 3) Na página LUZES, onde cada luz está na cena.
    if (tab_ == EditTab::Light) {
        drawLightMarkers(cena);
    }

    // 4) A faixa de botões de cima (modos e zoom) e a barra de status de baixo.
    ControlPanel::draw(cena, view_.mode(), hover_);
    drawStatusBar(cena);

    // 5) O quadro: a cena à esquerda e o painel de edição à direita.
    image_.width = frameWidth();
    image_.height = frameHeight();
    image_.pixels.assign(static_cast<std::size_t>(image_.width) * image_.height * 3, 0);
    for (int y = 0; y < size_; y++) {
        std::copy(cena.pixels.begin() + static_cast<std::size_t>(y) * size_ * 3,
                  cena.pixels.begin() + static_cast<std::size_t>(y + 1) * size_ * 3,
                  image_.pixels.begin() + static_cast<std::size_t>(y) * image_.width * 3);
    }
    EditPanel::draw(image_, size_, panelState());
}

std::string Application::statusText() const {
    if (!toast_.empty()) {
        return toast_;
    }
    if (focus_ >= 0) {
        return "DIGITANDO: ENTER APLICA, TAB PROXIMO CAMPO, ESC CANCELA";
    }
    if (hover_ >= 0) {
        return ControlPanel::tooltip(hover_);
    }
    const Vector3& eye = view_.camera().eye();
    std::ostringstream text;
    text << std::fixed << std::setprecision(1) << ViewState::name(view_.mode()) << "   ZOOM "
         << std::setprecision(2) << view_.zoomLevel() << "X   OLHO (" << std::setprecision(1)
         << eye.x << ", " << eye.y << ", " << eye.z << ")";
    return text.str();
}

void Application::drawStatusBar(Image& cena) const {
    constexpr int kBarHeight = 15;
    const int top = cena.height - kBarHeight;
    // Escurece o que já está desenhado (a barra continua deixando a cena aparecer).
    for (int y = top; y < cena.height; ++y) {
        for (int x = 0; x < cena.width; ++x) {
            unsigned char* pixel = &cena.pixels[(static_cast<std::size_t>(y) * cena.width + x) * 3];
            for (int c = 0; c < 3; ++c) {
                pixel[c] = static_cast<unsigned char>(pixel[c] * 25 / 100 + 8);
            }
        }
    }
    static const unsigned char kTexto[3] = {235, 235, 240};
    static const unsigned char kAviso[3] = {255, 225, 0};
    PixelFont::drawText(cena, 6, top + 4, PixelFont::toPanelText(statusText()),
                        toast_.empty() ? kTexto : kAviso, 1);
}

// Pinta o pixel (x, y) da imagem, se ele estiver dentro dela.
static void pintar(Image& imagem, int x, int y, const unsigned char cor[3]) {
    if (x < 0 || y < 0 || x >= imagem.width || y >= imagem.height) {
        return;
    }
    const std::size_t i = (static_cast<std::size_t>(y) * imagem.width + x) * 3;
    imagem.pixels[i] = cor[0];
    imagem.pixels[i + 1] = cor[1];
    imagem.pixels[i + 2] = cor[2];
}

// Reta de (x0, y0) até (x1, y1): anda em passos de 1 pixel na direção que varia
// mais (o algoritmo DDA). Em cada passo pinta um quadrado de lado 2 * raio + 1
// (raio 0 = reta fina, raio 1 = reta de 3 pixels).
static void desenharReta(Image& imagem, float x0, float y0, float x1, float y1, int raio,
                         const unsigned char cor[3]) {
    const float dx = x1 - x0;
    const float dy = y1 - y0;
    float maior = std::fabs(dx);
    if (std::fabs(dy) > maior) {
        maior = std::fabs(dy);
    }
    const int passos = static_cast<int>(maior) + 1;
    for (int k = 0; k <= passos; k++) {
        const float s = static_cast<float>(k) / static_cast<float>(passos);
        const int x = static_cast<int>(std::floor(x0 + s * dx));
        const int y = static_cast<int>(std::floor(y0 + s * dy));
        for (int a = -raio; a <= raio; a++) {
            for (int b = -raio; b <= raio; b++) {
                pintar(imagem, x + a, y + b, cor);
            }
        }
    }
}

// Anel de raio r em volta de (cx, cy): os pixels cuja distância ao centro fica
// entre r - espessura e r.
static void desenharAnel(Image& imagem, int cx, int cy, int r, int espessura,
                         const unsigned char cor[3]) {
    for (int y = -r; y <= r; y++) {
        for (int x = -r; x <= r; x++) {
            const float d = std::sqrt(static_cast<float>(x * x + y * y));
            if (d <= r + 0.5f && d >= r - espessura + 0.5f) {
                pintar(imagem, cx + x, cy + y, cor);
            }
        }
    }
}

void Application::drawLightMarkers(Image& cena) const {
    const unsigned char escuro[3] = {20, 20, 25};
    const unsigned char branco[3] = {255, 255, 255};
    const unsigned char amarelo[3] = {255, 225, 0};
    const Camera& camera = view_.camera();

    for (int i = 0; i < scene_.lightCount(); i++) {
        Vector3 posicao;
        if (!scene_.lightPosition(i, posicao)) {
            continue;  // ambiente e direcional não têm lugar na cena
        }
        float px = 0.0f;
        float py = 0.0f;
        if (!camera.projectPoint(posicao, size_, size_, px, py)) {
            continue;  // atrás da câmera
        }
        const unsigned char* cor = i == light_ ? amarelo : branco;

        // Spot: um traço do centro até onde fica posição + 1,5 * direção.
        if (scene_.spotLight(i) != nullptr) {
            const Vector3 ponta = posicao + scene_.spotLight(i)->direction() * 1.5f;
            float qx = 0.0f;
            float qy = 0.0f;
            if (camera.projectPoint(ponta, size_, size_, qx, qy)) {
                desenharReta(cena, px, py, qx, qy, 1, escuro);  // contorno escuro
                desenharReta(cena, px, py, qx, qy, 0, cor);     // por cima, fina, na cor
            }
        }

        // Fora da imagem (por exemplo, acima da tela): a marca fica na borda e o
        // nome ganha uma seta indicando o lado.
        std::string nome = PixelFont::toPanelText(scene_.lightShortName(i));
        int cx = static_cast<int>(std::floor(px));
        int cy = static_cast<int>(std::floor(py));
        if (cy < 0) nome = "^ " + nome;
        if (cy >= size_) nome = "V " + nome;
        if (cx < 0) nome = "< " + nome;
        if (cx >= size_) nome = nome + " >";
        // Limites: em cima ficam os botões de modo e embaixo a barra de status.
        const int topo = 30;
        const int fundo = size_ - 26;
        const int esquerda = 10;
        const int direita = size_ - 10;
        if (cy < topo) cy = topo;
        if (cy > fundo) cy = fundo;
        if (cx < esquerda) cx = esquerda;
        if (cx > direita) cx = direita;

        // Anel: um contorno escuro e, dentro dele, o anel na cor da marca.
        desenharAnel(cena, cx, cy, 8, 4, escuro);
        desenharAnel(cena, cx, cy, 7, 2, cor);

        // Nome numa etiqueta escura ao lado (ou à esquerda, se não couber).
        const int largura = static_cast<int>(nome.size()) * (PixelFont::GLYPH_WIDTH + 1) + 4;
        int tx = cx + 11;
        if (tx + largura > size_) {
            tx = cx - 11 - largura;
        }
        const int ty = cy - 5;
        fillRectangle(cena, tx, ty, tx + largura, ty + 11, escuro);
        PixelFont::drawText(cena, tx + 2, ty + 2, nome, cor, 1);
    }
}

void Application::showToast(const std::string& text) {
    toast_ = text;
    toastSeconds_ = kToastSeconds;
    composeNeeded_ = true;
}

void Application::hoverPixel(int px, int py) {
    const int index = px < size_ ? ControlPanel::buttonAt(px, py, size_) : -1;
    if (index != hover_) {
        hover_ = index;
        composeNeeded_ = true;  // só o quadro muda; a cena não precisa ser refeita
    }
}

void Application::onHover(double mouseX, double mouseY, int windowWidth, int windowHeight) {
    int px = 0;
    int py = 0;
    if (mouseToPixel(mouseX, mouseY, windowWidth, windowHeight, frameWidth(), frameHeight(), px,
                     py)) {
        hoverPixel(px, py);
    } else {
        hoverPixel(-1, -1);
    }
}

void Application::look(double dx, double dy) {
    // Arrastar para a direita vira a vista para a direita; arrastar para cima, para cima.
    const float yaw = static_cast<float>(dx) * kLookSensitivity;
    const float pitch = static_cast<float>(-dy) * kLookSensitivity;
    if (ObserverController::look(view_.camera(), yaw, pitch)) {
        dirty_ = true;
        lookingNow_ = true;
    }
}

void Application::onLook(double dx, double dy) {
    look(dx, dy);
}

void Application::scroll(double amount) {
    if (amount == 0.0) {
        return;
    }
    const double limited = std::max(-5.0, std::min(5.0, amount));
    view_.zoom(static_cast<float>(std::pow(static_cast<double>(kZoomStep), limited)));
    dirty_ = true;
}

void Application::onScroll(double amount) {
    scroll(amount);
}

std::string Application::saveImage(const std::string& folder) {
    // Procura o primeiro nome livre: captura_001.ppm, captura_002.ppm, ...
    std::string path;
    for (int number = 1; number < 10000; ++number) {
        std::ostringstream name;
        name << folder << (folder.empty() || folder.back() == '/' ? "" : "/") << "captura_"
             << std::setw(3) << std::setfill('0') << number << ".ppm";
        if (!std::ifstream(name.str()).good()) {
            path = name.str();
            break;
        }
    }
    if (path.empty()) {
        showToast("NAO FOI POSSIVEL SALVAR A IMAGEM");
        return "";
    }

    // Qualidade total e sem painéis: só a cena, como o comando "render" faz.
    const Image full = Renderer::render(scene_, view_.camera(), size_, size_, 1);
    if (!full.savePpm(path)) {
        showToast("NAO FOI POSSIVEL SALVAR A IMAGEM");
        return "";
    }
    std::cout << "Imagem salva em " << path << '\n';
    showToast("IMAGEM SALVA: " + path);
    return path;
}

std::vector<int> Application::editedObjects() const {
    std::vector<int> lista;
    if (selected_ < 0) {
        return lista;
    }
    if (wholeObject_) {
        return scene_.groupOf(selected_);
    }
    lista.push_back(selected_);
    return lista;
}

EditPanelState Application::panelState() const {
    EditPanelState state;
    state.step = moveStep_;
    state.wholeObject = wholeObject_;
    state.tab = tab_;
    state.objectTab = objectTab_;
    state.focusField = focus_;
    state.fieldText = fieldTexts_[static_cast<int>(tab_)];

    // Página CÂMERA: a base u, v, w e, sem nada digitado, os valores atuais.
    const Camera& camera = view_.camera();
    state.cameraU = camera.u();
    state.cameraV = camera.v();
    state.cameraW = camera.w();
    state.projectionName = ViewState::name(view_.mode());
    state.zoom = view_.zoomLevel();
    if (tab_ == EditTab::Camera && !cameraEdited_) {
        state.fieldText = cameraTexts();
    }

    // Página LUZES: um botão por luz e, sem nada digitado, os valores da escolhida.
    for (int i = 0; i < scene_.lightCount(); i++) {
        state.lightShortNames.push_back(scene_.lightShortName(i));
    }
    state.light = light_;
    if (light_ >= 0) {
        state.lightName = scene_.lightName(light_);
        state.lightAbout = scene_.lightAbout(light_);
        state.lightKind = scene_.lightKind(light_);
        if (tab_ == EditTab::Light && !lightEdited_) {
            state.fieldText = lightTexts(light_);
        }
    }

    if (selected_ < 0) {
        return state;
    }

    const EditableObject& objeto = scene_.editable(selected_);
    state.hasSelection = true;
    state.name = selectedName_;
    state.groupSize = static_cast<int>(scene_.groupOf(selected_).size());
    // O ponto clicado acompanha o objeto (andando, girando, escalando...).
    state.point = pickPoint();
    state.normal = pick_.hit.normal;
    state.distance = pick_.hit.t;
    // Distância de agora entre o olho e o ponto: |P - Eye| (a câmera pode ter andado).
    state.eyeDistance = (state.point - camera.eye()).length();
    state.offset = objeto.totalOffset();
    state.isMirror = objeto.mirrorOriginal() != nullptr;
    state.isCopy = scene_.isCopy(selected_);
    state.color = chosenColor_;
    state.hasOwnColor = objeto.hasOwnColor();
    if (objeto.hasOwnColor()) {
        state.colorIndex = EditPanel::paletteIndex(objeto.color());
    }
    state.inheritsColor = !objeto.hasOwnColor() && objeto.paintMaterial() != nullptr;

    state.hasTransform = objeto.hasLinear();
    // Ponto fixo vazio: os campos mostram o centro do objeto (é ele que vale).
    const int pivo = EditPanel::pivotField(tab_);
    if (pivo >= 0 && state.fieldText[pivo].empty() && state.fieldText[pivo + 1].empty() &&
        state.fieldText[pivo + 2].empty()) {
        const Vector3 center = selectionCenter();
        state.fieldText[pivo] = formatField(center.x);
        state.fieldText[pivo + 1] = formatField(center.y);
        state.fieldText[pivo + 2] = formatField(center.z);
    }
    if (tab_ == EditTab::Move && !moveEdited_) {
        // Sem nada digitado, os campos mostram onde o objeto está agora.
        const Vector3 center = selectionCenter();
        state.fieldText = {formatField(center.x), formatField(center.y), formatField(center.z)};
    }
    if (tab_ == EditTab::Rotate) {
        // O quatérnio q = (x, y, z, w) = (eixo * sen(a/2), cos(a/2)) dos campos de cima.
        const std::vector<std::string>& f = fieldTexts_[static_cast<int>(EditTab::Rotate)];
        float ax = 0.0f, ay = 0.0f, az = 0.0f, graus = 0.0f;
        if (parseNumber(f[0], ax) && parseNumber(f[1], ay) && parseNumber(f[2], az) &&
            parseNumber(f[3], graus) && Vector3(ax, ay, az).length() > 1e-6f) {
            const Quaternion q = Quaternion::fromAxisAngle(Vector3(ax, ay, az).normalized(),
                                                           graus * 3.14159265f / 180.0f);
            state.preview = "Q = (" + formatField(q.x) + ", " + formatField(q.y) + ", " +
                            formatField(q.z) + ", " + formatField(q.w) + ")";
        } else {
            state.preview = "EIXO OU ÂNGULO INVÁLIDO";
        }
    }
    return state;
}

void Application::onKey(char key) {
    if (focus_ >= 0) {
        typeKey(key);
        return;
    }
    if (key == '0') {
        view_.reset();
        dirty_ = true;
        showToast("VISTA INICIAL");
        return;
    }
    if (key == 'p') {
        saveImage();
        return;
    }
    if (key == 'r') {
        apply(ControlPanel::buttonClick(ControlPanel::kButtonCount - 1));
        return;
    }
    if (key >= '1' && key < '1' + 8) {
        apply(ControlPanel::buttonClick(key - '1'));
        return;
    }
    if (key == '+') {
        apply({PanelClick::Kind::ZoomIn, ViewMode::Perspective});
        return;
    }
    if (key == '-') {
        apply({PanelClick::Kind::ZoomOut, ViewMode::Perspective});
        return;
    }

    // Teclas de mover o objeto selecionado: minúscula = sentido negativo,
    // maiúscula = positivo ('x' = X-, 'X' = X+, e assim por diante).
    EditClick click;
    click.action = EditAction::Move;
    if (key == 'x') click.direction = Vector3(-1.0f, 0.0f, 0.0f);
    else if (key == 'X') click.direction = Vector3(1.0f, 0.0f, 0.0f);
    else if (key == 'y') click.direction = Vector3(0.0f, -1.0f, 0.0f);
    else if (key == 'Y') click.direction = Vector3(0.0f, 1.0f, 0.0f);
    else if (key == 'z') click.direction = Vector3(0.0f, 0.0f, -1.0f);
    else if (key == 'Z') click.direction = Vector3(0.0f, 0.0f, 1.0f);
    else return;
    applyEdit(click);
}

void Application::apply(const PanelClick& click) {
    switch (click.kind) {
        case PanelClick::Kind::SetMode:
            view_.setMode(click.mode);
            break;
        case PanelClick::Kind::ZoomIn:
            view_.zoom(kZoomStep);
            break;
        case PanelClick::Kind::ZoomOut:
            view_.zoom(1.0f / kZoomStep);
            break;
        case PanelClick::Kind::ResetScene:
            resetScene();
            break;
    }
    dirty_ = true;
}

void Application::resetScene() {
    // Todas as peças: posição, giro, escala, cisalhamento e cor voltam ao original.
    for (int i = 0; i < scene_.objectCount(); ++i) {
        scene_.editable(i).resetPosition();
        scene_.editable(i).resetColor();
    }
    // As cópias espelhadas somem (e saem do pick). Se a seleção era uma cópia, ela sai.
    scene_.removeCopies();
    rebuildPicker();
    if (selected_ >= scene_.objectCount()) {
        selected_ = -1;
        selectedName_.clear();
    }
    // As luzes voltam aos valores do começo.
    scene_.resetLights();
    lightEdited_ = false;
    moveEdited_ = false;
    focus_ = -1;
    draggingChannel_ = -1;
    // Os campos de giro, escala, cisalhamento e espelho voltam aos valores iniciais.
    fieldTexts_[static_cast<int>(EditTab::Rotate)] = {"0", "1", "0", "15", "", "", ""};
    fieldTexts_[static_cast<int>(EditTab::Scale)] = {"1", "1", "1", "", "", ""};
    fieldTexts_[static_cast<int>(EditTab::Shear)] = {"0", "0", "0", "0", "0", "0", "", "", ""};
    fieldTexts_[static_cast<int>(EditTab::Mirror)] = {"", "", "", "1", "0", "0"};
    std::cout << "Cena resetada: tudo voltou ao lugar, à cor original e às luzes do começo\n";
    showToast("CENA RESETADA");
    composeNeeded_ = true;
}

void Application::applyEdit(const EditClick& click) {
    if (click.action == EditAction::SetStep) {
        moveStep_ = click.step;
        composeNeeded_ = true;
        return;
    }

    // Abas, câmera e luzes: funcionam sem nenhum objeto selecionado.
    if (click.action == EditAction::SetTab) {
        setTab(click.tab);
        return;
    }
    if (click.action == EditAction::FocusField &&
        (tab_ == EditTab::Camera || tab_ == EditTab::Light)) {
        if (click.field < 0 || click.field >= (int)fieldTexts_[static_cast<int>(tab_)].size()) {
            return;
        }
        // Começa a digitar a partir dos valores atuais (assim só se troca o que quiser).
        if (tab_ == EditTab::Camera && !cameraEdited_) {
            fieldTexts_[static_cast<int>(EditTab::Camera)] = cameraTexts();
            cameraEdited_ = true;
        }
        if (tab_ == EditTab::Light && !lightEdited_) {
            fieldTexts_[static_cast<int>(EditTab::Light)] = lightTexts(light_);
            lightEdited_ = true;
        }
        focus_ = click.field;
        fresh_ = true;
        composeNeeded_ = true;
        return;
    }
    if (click.action == EditAction::CameraApply) {
        applyCamera();
        return;
    }
    if (click.action == EditAction::SelectLight) {
        selectLight(click.light);
        return;
    }
    if (click.action == EditAction::LightApply) {
        applyLight();
        return;
    }
    if (click.action == EditAction::LightsReset) {
        scene_.resetLights();
        lightEdited_ = false;
        std::cout << "Luzes voltaram aos valores do começo\n";
        showToast("LUZES ORIGINAIS");
        dirty_ = true;
        quickRender_ = true;
        return;
    }

    if (click.action == EditAction::None || selected_ < 0) {
        return;  // nada selecionado: não há o que editar
    }
    if (click.action == EditAction::Deselect) {
        selected_ = -1;
        selectedName_.clear();
        moveEdited_ = false;
        composeNeeded_ = true;
        return;
    }
    if (click.action == EditAction::SelectWhole || click.action == EditAction::SelectPiece) {
        wholeObject_ = click.action == EditAction::SelectWhole;
        moveEdited_ = false;
        composeNeeded_ = true;  // muda só o contorno e o painel
        return;
    }

    if (click.action == EditAction::FocusField) {
        if (click.field < 0 || click.field >= (int)fieldTexts_[static_cast<int>(tab_)].size()) {
            return;
        }
        // Ponto fixo vazio (= o centro): começa a digitar a partir do centro.
        const int pivo = EditPanel::pivotField(tab_);
        std::vector<std::string>& f = fieldTexts_[static_cast<int>(tab_)];
        if (pivo >= 0 && click.field >= pivo && click.field < pivo + 3 && f[pivo].empty() &&
            f[pivo + 1].empty() && f[pivo + 2].empty()) {
            const Vector3 center = selectionCenter();
            f[pivo] = formatField(center.x);
            f[pivo + 1] = formatField(center.y);
            f[pivo + 2] = formatField(center.z);
        }
        if (tab_ == EditTab::Move && !moveEdited_) {
            // Começa a digitar a partir da posição atual.
            const Vector3 center = selectionCenter();
            fieldTexts_[static_cast<int>(EditTab::Move)] = {formatField(center.x),
                                                            formatField(center.y),
                                                            formatField(center.z)};
            moveEdited_ = true;
        }
        focus_ = click.field;
        fresh_ = true;
        composeNeeded_ = true;
        return;
    }

    // Ponto fixo: CENTRO apaga os campos (vazio = o centro); PONTO CLICADO copia o pick.
    if (click.action == EditAction::PivotCenter || click.action == EditAction::PivotPick) {
        const int pivo = EditPanel::pivotField(tab_);
        if (pivo < 0) {
            return;
        }
        std::vector<std::string>& f = fieldTexts_[static_cast<int>(tab_)];
        if (click.action == EditAction::PivotCenter) {
            f[pivo] = "";
            f[pivo + 1] = "";
            f[pivo + 2] = "";
        } else {
            const Vector3 p = pickPoint();
            f[pivo] = formatField(p.x);
            f[pivo + 1] = formatField(p.y);
            f[pivo + 2] = formatField(p.z);
        }
        composeNeeded_ = true;
        return;
    }
    // Espelho: o plano pode passar pelo ponto clicado, com a normal de lá.
    if (click.action == EditAction::MirrorPlanePick) {
        const Vector3 p = pickPoint();
        const Vector3 n = pick_.hit.normal;
        fieldTexts_[static_cast<int>(EditTab::Mirror)] = {
            formatField(p.x), formatField(p.y), formatField(p.z),
            formatField(n.x), formatField(n.y), formatField(n.z)};
        composeNeeded_ = true;
        return;
    }
    if (click.action == EditAction::MirrorSelf || click.action == EditAction::MirrorCopy) {
        mirrorEdited(click.action == EditAction::MirrorCopy);
        return;
    }

    // Rotação (quatérnio), escala e cisalhamento: viram uma matriz aplicada ao objeto,
    // em torno do ponto fixo (o centro, se os campos estiverem vazios).
    Vector3 pivot;
    const bool linear = click.action == EditAction::RotateApply ||
                        click.action == EditAction::RotateAxis ||
                        click.action == EditAction::ScaleApply ||
                        click.action == EditAction::ScaleUniform ||
                        click.action == EditAction::ShearApply;
    if (linear) {
        EditTab abaDoPivo = EditTab::Rotate;
        if (click.action == EditAction::ScaleApply || click.action == EditAction::ScaleUniform) {
            abaDoPivo = EditTab::Scale;
        }
        if (click.action == EditAction::ShearApply) {
            abaDoPivo = EditTab::Shear;
        }
        if (!readPivot(abaDoPivo, pivot)) {
            showToast("PONTO FIXO INVALIDO");
            return;
        }
    }
    if (click.action == EditAction::RotateApply || click.action == EditAction::RotateAxis) {
        const std::vector<std::string>& f = fieldTexts_[static_cast<int>(EditTab::Rotate)];
        float ax = 0.0f, ay = 0.0f, az = 0.0f, graus = 0.0f;
        if (!parseNumber(f[3], graus)) {
            showToast("ANGULO INVALIDO");
            return;
        }
        Vector3 axis;
        if (click.action == EditAction::RotateAxis) {
            axis = click.direction;  // um eixo do mundo: X, Y ou Z, no sentido - ou +
        } else {
            if (!parseNumber(f[0], ax) || !parseNumber(f[1], ay) || !parseNumber(f[2], az)) {
                showToast("EIXO INVALIDO");
                return;
            }
            axis = Vector3(ax, ay, az);
        }
        if (axis.length() < 1e-6f) {
            showToast("O EIXO NAO PODE SER NULO");
            return;
        }
        // q = (eixo * sen(a/2), cos(a/2)): o quatérnio da rotação de "graus" em torno do eixo.
        const Quaternion q = Quaternion::fromAxisAngle(axis.normalized(), graus * 3.14159265f / 180.0f);
        if (applyLinearToEdited(Matrix4::rotation(q), pivot,
                                "Girou " + formatField(graus) + " graus")) {
            showToast("GIRO APLICADO (QUATERNIO)");
        }
        return;
    }
    if (click.action == EditAction::ScaleApply || click.action == EditAction::ScaleUniform) {
        float sx = click.factor, sy = click.factor, sz = click.factor;
        if (click.action == EditAction::ScaleApply) {
            const std::vector<std::string>& f = fieldTexts_[static_cast<int>(EditTab::Scale)];
            if (!parseNumber(f[0], sx) || !parseNumber(f[1], sy) || !parseNumber(f[2], sz)) {
                showToast("FATOR DE ESCALA INVALIDO");
                return;
            }
        }
        if (std::fabs(sx) < 0.01f || std::fabs(sy) < 0.01f || std::fabs(sz) < 0.01f) {
            showToast("FATOR DE ESCALA PERTO DE ZERO: NAO APLICADO");
            return;
        }
        if (applyLinearToEdited(Matrix4::scale(Vector3(sx, sy, sz)), pivot, "Escalou")) {
            showToast("ESCALA APLICADA");
        }
        return;
    }
    if (click.action == EditAction::ShearApply) {
        const std::vector<std::string>& f = fieldTexts_[static_cast<int>(EditTab::Shear)];
        float v[6] = {};
        for (int i = 0; i < 6; ++i) {
            if (!parseNumber(f[i], v[i])) {
                showToast("FATOR DE CISALHAMENTO INVALIDO");
                return;
            }
        }
        if (applyLinearToEdited(Matrix4::shear(v[0], v[1], v[2], v[3], v[4], v[5]), pivot,
                                "Cisalhou")) {
            showToast("CISALHAMENTO APLICADO");
        }
        return;
    }

    // Cor: a escolhida passa a ser a das barras (um atalho da paleta ou um canal novo).
    if (click.action == EditAction::SetColor) {
        chosenColor_ = EditPanel::paletteColor(click.colorIndex);
    } else if (click.action == EditAction::SetChannel) {
        if (click.channel == 0) chosenColor_.r = click.value;
        if (click.channel == 1) chosenColor_.g = click.value;
        if (click.channel == 2) chosenColor_.b = click.value;
    }

    // O deslocamento de um Move (botão ou seta) ou de um MoveTo (posição digitada).
    Vector3 delta = click.direction * moveStep_;
    if (click.action == EditAction::MoveTo) {
        const std::vector<std::string>& f = fieldTexts_[static_cast<int>(EditTab::Move)];
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (moveEdited_ && (!parseNumber(f[0], x) || !parseNumber(f[1], y) || !parseNumber(f[2], z))) {
            showToast("COORDENADA INVALIDA");
            return;
        }
        const Vector3 center = selectionCenter();
        delta = moveEdited_ ? Vector3(x, y, z) - center : Vector3(0.0f, 0.0f, 0.0f);
    }
    if (click.action == EditAction::Move || click.action == EditAction::MoveTo ||
        click.action == EditAction::ResetPosition) {
        moveEdited_ = false;  // o centro mudou: os campos voltam a mostrar a posição atual
    }

    // Todas as peças que estão sendo editadas (o objeto inteiro ou só a peça).
    const std::vector<int> editados = editedObjects();
    for (int k = 0; k < (int)editados.size(); k++) {
        EditableObject& objeto = scene_.editable(editados[k]);

        if (click.action == EditAction::Move || click.action == EditAction::MoveTo) {
            // Um espelho cujo original também está sendo movido: quem anda é o
            // plano do espelho (assim o espelho anda igual ao resto do objeto).
            bool originalJunto = false;
            if (objeto.mirrorOriginal() != nullptr) {
                const int original = scene_.indexOf(objeto.mirrorOriginal());
                for (int j = 0; j < (int)editados.size(); j++) {
                    if (editados[j] == original) {
                        originalJunto = true;
                    }
                }
            }
            if (originalJunto) {
                objeto.movePlane(delta);
            } else {
                objeto.move(delta);
            }
        } else if (click.action == EditAction::ResetPosition) {
            objeto.resetPosition();
        } else if (click.action == EditAction::SetColor ||
                   click.action == EditAction::SetChannel) {
            objeto.setColor(chosenColor_);
        } else if (click.action == EditAction::ResetColor) {
            objeto.resetColor();
        }
    }

    // Conta o que aconteceu no terminal.
    const std::string alvo = wholeObject_ ? Scene::groupName(selectedName_) + " (objeto inteiro)"
                                          : selectedName_;
    if (click.action == EditAction::Move || click.action == EditAction::MoveTo) {
        const Vector3 d = scene_.editable(selected_).totalOffset();
        std::cout << "Moveu " << alvo << ": deslocamento agora (" << d.x << ", " << d.y << ", "
                  << d.z << ")\n";
    } else if (click.action == EditAction::ResetPosition) {
        std::cout << "Voltou ao lugar: " << alvo << '\n';
    } else if (click.action == EditAction::SetColor || click.action == EditAction::SetChannel) {
        std::cout << "Pintou " << alvo << " de RGB (" << static_cast<int>(chosenColor_.r * 255.0f + 0.5f)
                  << ", " << static_cast<int>(chosenColor_.g * 255.0f + 0.5f) << ", "
                  << static_cast<int>(chosenColor_.b * 255.0f + 0.5f) << ")\n";
    } else if (click.action == EditAction::ResetColor) {
        std::cout << "Cor original: " << alvo << '\n';
    }

    // A cena mudou: primeiro uma imagem rápida, depois a completa.
    dirty_ = true;
    quickRender_ = true;
    composeNeeded_ = true;
}

void Application::onClick(double mouseX, double mouseY, int windowWidth, int windowHeight) {
    int px = 0;
    int py = 0;
    if (mouseToPixel(mouseX, mouseY, windowWidth, windowHeight, frameWidth(), frameHeight(), px,
                     py)) {
        clickPixel(px, py);
    }
}

void Application::onDrag(double mouseX, double mouseY, int windowWidth, int windowHeight) {
    int px = 0;
    int py = 0;
    if (mouseToPixel(mouseX, mouseY, windowWidth, windowHeight, frameWidth(), frameHeight(), px,
                     py)) {
        dragPixel(px, py);
    }
}

void Application::dragPixel(int px, int py) {
    (void)py;  // ao arrastar, só a coluna importa (o mouse pode sair um pouco da barra)
    if (draggingChannel_ < 0 || selected_ < 0) {
        return;
    }
    EditClick click;
    click.action = EditAction::SetChannel;
    click.channel = draggingChannel_;
    click.value = EditPanel::sliderValue(px - size_);

    // Se o valor não mudou, não precisa renderizar de novo.
    float atual = chosenColor_.b;
    if (draggingChannel_ == 0) atual = chosenColor_.r;
    if (draggingChannel_ == 1) atual = chosenColor_.g;
    if (click.value == atual && scene_.editable(selected_).hasOwnColor()) {
        return;
    }
    applyEdit(click);
}

void Application::clickPixel(int px, int py) {
    draggingChannel_ = -1;
    focus_ = -1;  // clicar fora de um campo fecha a digitação (FocusField abre de novo)

    // À direita da cena: painel de edição.
    if (px >= size_) {
        EditClick edit;
        if (EditPanel::hit(px - size_, py, panelState(), edit)) {
            if (edit.action == EditAction::SetChannel) {
                draggingChannel_ = edit.channel;  // daqui em diante, arrastar muda essa barra
            }
            applyEdit(edit);
        }
        return;
    }

    PanelClick click;
    if (ControlPanel::hit(px, py, size_, click)) {
        apply(click);
        return;
    }

    pick_ = picker_.pick(view_.camera(), px, py, size_, size_);
    selected_ = pick_.found ? pick_.index : -1;
    selectedName_ = pick_.found ? pick_.name : "";
    moveEdited_ = false;
    if (selected_ >= 0) {
        pickLocal_ = scene_.editable(selected_).toLocal(pick_.hit.point);
        // As barras começam com a cor que o objeto tem no ponto clicado: a
        // pintura, se houver, ou o kd do material (já com a textura) ali.
        const EditableObject& objeto = scene_.editable(selected_);
        if (objeto.hasOwnColor()) {
            chosenColor_ = objeto.color();
        } else if (pick_.hit.material != nullptr) {
            const Color kd = pick_.hit.material->diffuseAt(pick_.hit.u, pick_.hit.v);
            chosenColor_ = Color(limitar(kd.r), limitar(kd.g), limitar(kd.b));
        }
    }
    pickText_ = Picker::describe(pick_);
    std::cout << "Pick no pixel (" << px << ", " << py << ")\n" << pickText_ << "\n\n";
    composeNeeded_ = true;  // o contorno e o painel mudam; a cena não precisa ser refeita
}

std::string Application::title() const {
    std::ostringstream text;
    text << "Vila do Chaves | " << ViewState::name(view_.mode()) << " | zoom " << std::fixed
         << std::setprecision(2) << view_.zoomLevel() << "x";
    if (!selectedName_.empty()) {
        text << " | Selecionado: " << selectedName_;
    }
    return text.str();
}

// ---------------------------------------------------------------------- abas e campos

void Application::setTab(EditTab tab) {
    tab_ = tab;
    if (EditPanel::isObjectTab(tab)) {
        objectTab_ = tab;
    }
    focus_ = -1;
    moveEdited_ = false;
    // O que foi digitado e não aplicado na câmera ou na luz é esquecido.
    cameraEdited_ = false;
    lightEdited_ = false;
    composeNeeded_ = true;
}

Vector3 Application::selectionCenter() const {
    if (selected_ < 0) {
        return Vector3(0.0f, 0.0f, 0.0f);
    }
    bool any = false;
    Vector3 minimo(0.0f, 0.0f, 0.0f);
    Vector3 maximo(0.0f, 0.0f, 0.0f);
    for (int i : editedObjects()) {
        Vector3 lo;
        Vector3 hi;
        if (!scene_.editable(i).bounds(lo, hi)) {
            continue;
        }
        if (!any) {
            minimo = lo;
            maximo = hi;
            any = true;
        } else {
            minimo = Vector3(std::fmin(minimo.x, lo.x), std::fmin(minimo.y, lo.y),
                             std::fmin(minimo.z, lo.z));
            maximo = Vector3(std::fmax(maximo.x, hi.x), std::fmax(maximo.y, hi.y),
                             std::fmax(maximo.z, hi.z));
        }
    }
    if (!any) {
        return scene_.editable(selected_).totalOffset();  // sem caixa: o deslocamento
    }
    return (minimo + maximo) * 0.5f;
}

bool Application::parseNumber(const std::string& text, float& value) {
    if (text.empty()) {
        return false;
    }
    std::string fixed = text;
    std::replace(fixed.begin(), fixed.end(), ',', '.');
    char* end = nullptr;
    const float parsed = std::strtof(fixed.c_str(), &end);
    if (end == fixed.c_str() || *end != '\0' || !std::isfinite(parsed)) {
        return false;
    }
    value = parsed;
    return true;
}

void Application::typeKey(char key) {
    std::string& text = fieldTexts_[static_cast<int>(tab_)][focus_];
    composeNeeded_ = true;

    if (key == 27) {  // Esc: sai do campo, mantendo o que foi digitado
        focus_ = -1;
        // Na câmera e nas luzes o Esc cancela: os campos voltam a mostrar os valores atuais.
        if (tab_ == EditTab::Camera) cameraEdited_ = false;
        if (tab_ == EditTab::Light) lightEdited_ = false;
        return;
    }
    if (key == '\n') {  // Enter: aplica o que a aba pede
        focus_ = -1;
        applyCurrentTab();
        return;
    }
    if (key == '\t') {  // Tab: próximo campo
        focus_ = (focus_ + 1) % (int)fieldTexts_[static_cast<int>(tab_)].size();
        fresh_ = true;
        return;
    }
    if (key == '\b') {
        if (fresh_) {
            text.clear();
            fresh_ = false;
        } else if (!text.empty()) {
            text.pop_back();
        }
        moveEdited_ = moveEdited_ || tab_ == EditTab::Move;
        return;
    }

    if (key == ',') key = '.';
    const bool digit = key >= '0' && key <= '9';
    const bool point = key == '.';
    const bool minus = key == '-';
    if (!digit && !point && !minus) {
        return;  // as outras teclas não escrevem nada
    }
    if (fresh_) {  // a primeira tecla troca o texto antigo
        text.clear();
        fresh_ = false;
    }
    if (static_cast<int>(text.size()) >= EditPanel::FIELD_CHARS) return;
    if (point && text.find('.') != std::string::npos) return;
    if (minus && !text.empty()) return;
    text += key;
    moveEdited_ = moveEdited_ || tab_ == EditTab::Move;
}

void Application::applyCurrentTab() {
    EditClick click;
    switch (tab_) {
        case EditTab::Move: click.action = EditAction::MoveTo; break;
        case EditTab::Rotate: click.action = EditAction::RotateApply; break;
        case EditTab::Scale: click.action = EditAction::ScaleApply; break;
        case EditTab::Shear: click.action = EditAction::ShearApply; break;
        case EditTab::Camera: click.action = EditAction::CameraApply; break;
        case EditTab::Light: click.action = EditAction::LightApply; break;
        case EditTab::Mirror:
            // Duas opções: o Enter não adivinha qual delas se quer.
            showToast("USE ESPELHAR O PROPRIO OU CRIAR COPIA");
            return;
        case EditTab::Color: return;
        case EditTab::Help: return;
    }
    applyEdit(click);
}

bool Application::applyLinearToEdited(const Matrix4& transform, const Vector3& pivot,
                                      const std::string& what) {
    // O mesmo pivot para todas as peças: o objeto inteiro gira como um corpo só.
    try {
        for (int i : editedObjects()) {
            scene_.editable(i).applyLinear(transform, pivot);
        }
    } catch (const std::invalid_argument&) {
        showToast("TRANSFORMACAO SEM INVERSA: NAO APLICADA");
        return false;
    }
    const std::string alvo = wholeObject_ ? Scene::groupName(selectedName_) + " (objeto inteiro)"
                                          : selectedName_;
    std::cout << what << ": " << alvo << ", em torno de (" << pivot.x << ", " << pivot.y << ", "
              << pivot.z << ")\n";
    moveEdited_ = false;
    dirty_ = true;
    quickRender_ = true;
    composeNeeded_ = true;
    return true;
}

// ---------------------------------------------------------------------- ponto clicado e ponto fixo

Vector3 Application::pickPoint() const {
    if (selected_ < 0) {
        return Vector3(0.0f, 0.0f, 0.0f);
    }
    // No clique guardamos o ponto no espaço do objeto original; aqui ele volta para
    // o mundo com as edições de agora (deslocamento, giro, escala, cisalhamento).
    return scene_.editable(selected_).toWorld(pickLocal_);
}

bool Application::readPivot(EditTab tab, Vector3& pivot) const {
    const int k = EditPanel::pivotField(tab);
    const std::vector<std::string>& f = fieldTexts_[static_cast<int>(tab)];
    if (k < 0) {
        pivot = selectionCenter();
        return true;
    }
    if (f[k].empty() && f[k + 1].empty() && f[k + 2].empty()) {
        pivot = selectionCenter();  // nada digitado: o centro do objeto
        return true;
    }
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!parseNumber(f[k], x) || !parseNumber(f[k + 1], y) || !parseNumber(f[k + 2], z)) {
        return false;
    }
    pivot = Vector3(x, y, z);
    return true;
}

// ---------------------------------------------------------------------- espelho

void Application::mirrorEdited(bool copy) {
    // O plano: um ponto P0 (campos 0 a 2; vazio = o centro) e a normal N (campos 3 a 5).
    Vector3 p0;
    if (!readPivot(EditTab::Mirror, p0)) {
        showToast("PONTO DO PLANO INVALIDO");
        return;
    }
    const std::vector<std::string>& f = fieldTexts_[static_cast<int>(EditTab::Mirror)];
    float nx = 0.0f, ny = 0.0f, nz = 0.0f;
    if (!parseNumber(f[3], nx) || !parseNumber(f[4], ny) || !parseNumber(f[5], nz)) {
        showToast("NORMAL DO PLANO INVALIDA");
        return;
    }
    const Vector3 n(nx, ny, nz);
    if (n.length() < 1e-6f) {
        showToast("A NORMAL DO PLANO NAO PODE SER NULA");
        return;
    }

    if (!copy) {
        // O próprio objeto: a matriz de reflexão já leva o ponto P0 em conta
        //     R(p) = p - 2 ((p - P0) . n) n      (n unitária)
        // então o pivot é a origem (T(0) R T(0) = R).
        if (applyLinearToEdited(Matrix4::reflection(p0, n), Vector3(0.0f, 0.0f, 0.0f), "Espelhou")) {
            showToast("ESPELHADO NO PLANO");
        }
        return;
    }

    // Cópia: um objeto novo para cada peça editada, todos com o mesmo número (assim a
    // cópia inteira forma um grupo). A seleção passa para a cópia da peça clicada.
    const std::vector<int> editados = editedObjects();
    const int numero = scene_.newCopyNumber();
    int copiaDoSelecionado = -1;
    try {
        for (int k = 0; k < (int)editados.size(); k++) {
            const int nova = scene_.addMirrorCopy(editados[k], p0, n, numero);
            picker_.add(scene_.objects()[nova], scene_.names()[nova]);
            if (editados[k] == selected_) {
                copiaDoSelecionado = nova;
            }
        }
    } catch (const std::invalid_argument&) {
        showToast("NAO FOI POSSIVEL CRIAR A COPIA");
        return;
    }
    std::cout << "Criou a cópia espelhada " << numero << " (" << editados.size()
              << " peça(s)) no plano por (" << p0.x << ", " << p0.y << ", " << p0.z
              << ") com normal (" << n.x << ", " << n.y << ", " << n.z << ")\n";

    if (copiaDoSelecionado >= 0) {
        // O ponto clicado e a normal também passam para o outro lado do plano.
        const Matrix4 r = Matrix4::reflection(p0, n);
        const Vector3 ponto = r.transformPoint(pickPoint());
        const Vector3 u = n.normalized();
        const Vector3 normal = pick_.hit.normal - u * (2.0f * pick_.hit.normal.dot(u));
        selected_ = copiaDoSelecionado;
        selectedName_ = scene_.names()[selected_];
        pick_.index = selected_;
        pick_.name = selectedName_;
        pick_.hit.point = ponto;
        pick_.hit.normal = normal;
        pickLocal_ = scene_.editable(selected_).toLocal(ponto);
    }
    moveEdited_ = false;
    showToast("COPIA ESPELHADA CRIADA (JA SELECIONADA)");
    dirty_ = true;
    quickRender_ = true;
    composeNeeded_ = true;
}

void Application::rebuildPicker() {
    picker_.clear();
    for (int i = 0; i < scene_.objectCount(); i++) {
        picker_.add(scene_.objects()[i], scene_.names()[i]);
    }
}

// ---------------------------------------------------------------------- câmera

std::vector<std::string> Application::cameraTexts() const {
    const Camera& c = view_.camera();
    std::vector<std::string> t;
    t.push_back(formatField(c.eye().x));
    t.push_back(formatField(c.eye().y));
    t.push_back(formatField(c.eye().z));
    t.push_back(formatField(c.at().x));
    t.push_back(formatField(c.at().y));
    t.push_back(formatField(c.at().z));
    t.push_back(formatField(c.up().x));
    t.push_back(formatField(c.up().y));
    t.push_back(formatField(c.up().z));
    t.push_back(formatField(c.focalDistance()));
    t.push_back(formatField(c.window().xmin));
    t.push_back(formatField(c.window().xmax));
    t.push_back(formatField(c.window().ymin));
    t.push_back(formatField(c.window().ymax));
    return t;
}

void Application::applyCamera() {
    // Sem nada digitado, os campos valem o que a câmera já tem (não muda nada).
    std::vector<std::string> f = fieldTexts_[static_cast<int>(EditTab::Camera)];
    if (!cameraEdited_) {
        f = cameraTexts();
    }
    float v[14];
    for (int i = 0; i < 14; i++) {
        if (!parseNumber(f[i], v[i])) {
            showToast("CAMPO DA CAMERA INVALIDO");
            return;
        }
    }
    const Vector3 eye(v[0], v[1], v[2]);
    const Vector3 at(v[3], v[4], v[5]);
    const Vector3 up(v[6], v[7], v[8]);
    const float d = v[9];
    Window janela;
    janela.xmin = v[10];
    janela.xmax = v[11];
    janela.ymin = v[12];
    janela.ymax = v[13];

    // Confere tudo antes de mexer na câmera, para não aplicar só uma parte.
    if (!(d > 0.0f)) {
        showToast("D (DISTANCIA FOCAL) PRECISA SER MAIOR QUE 0");
        return;
    }
    if (!(janela.xmin < janela.xmax) || !(janela.ymin < janela.ymax)) {
        showToast("JANELA: PRECISA XMIN < XMAX E YMIN < YMAX");
        return;
    }
    if ((eye - at).length() < 1e-6f) {
        showToast("EYE E AT NAO PODEM SER O MESMO PONTO");
        return;
    }
    // Up é um VETOR (uma direção), não um ponto: u = Up x w só existe se Up não
    // for nulo nem paralelo a w = (Eye - At) / |Eye - At|.
    const Vector3 w = (eye - at).normalized();
    if (up.normalized().cross(w).length() < 1e-6f) {
        showToast("UP NAO PODE SER NULO NEM PARALELO A EYE - AT");
        return;
    }
    try {
        view_.camera().lookAt(eye, at, up);
        view_.camera().setFocalDistance(d);
        view_.camera().setWindow(janela);
    } catch (const std::invalid_argument&) {
        showToast("CAMERA INVALIDA: NADA MUDOU");
        return;
    }
    cameraEdited_ = false;
    std::cout << "Câmera: Eye (" << eye.x << ", " << eye.y << ", " << eye.z << "), At (" << at.x
              << ", " << at.y << ", " << at.z << "), Up (" << up.x << ", " << up.y << ", "
              << up.z << "), d = " << d << '\n';
    showToast("CAMERA APLICADA");
    dirty_ = true;
}

// ---------------------------------------------------------------------- luzes

std::vector<std::string> Application::lightTexts(int i) const {
    std::vector<std::string> t;
    if (i < 0 || i >= scene_.lightCount()) {
        return t;
    }
    Color cor;
    if (scene_.ambientLight(i) != nullptr) cor = scene_.ambientLight(i)->intensity();
    if (scene_.directionalLight(i) != nullptr) cor = scene_.directionalLight(i)->intensity();
    if (scene_.pointLight(i) != nullptr) cor = scene_.pointLight(i)->intensity();
    if (scene_.spotLight(i) != nullptr) cor = scene_.spotLight(i)->intensity();
    t.push_back(formatField(cor.r));
    t.push_back(formatField(cor.g));
    t.push_back(formatField(cor.b));

    if (scene_.directionalLight(i) != nullptr) {
        const Vector3 d = scene_.directionalLight(i)->directionToLight();
        t.push_back(formatField(d.x));
        t.push_back(formatField(d.y));
        t.push_back(formatField(d.z));
    }
    if (scene_.pointLight(i) != nullptr) {
        const Vector3 p = scene_.pointLight(i)->position();
        t.push_back(formatField(p.x));
        t.push_back(formatField(p.y));
        t.push_back(formatField(p.z));
    }
    if (scene_.spotLight(i) != nullptr) {
        const SpotLight* spot = scene_.spotLight(i);
        t.push_back(formatField(spot->position().x));
        t.push_back(formatField(spot->position().y));
        t.push_back(formatField(spot->position().z));
        t.push_back(formatField(spot->direction().x));
        t.push_back(formatField(spot->direction().y));
        t.push_back(formatField(spot->direction().z));
        // Os ângulos ficam em radianos na luz; no painel, em graus.
        t.push_back(formatField(spot->innerCutoff() * 180.0f / PI));
        t.push_back(formatField(spot->outerCutoff() * 180.0f / PI));
    }
    return t;
}

void Application::selectLight(int i) {
    if (i < 0 || i >= scene_.lightCount()) {
        return;
    }
    light_ = i;
    lightEdited_ = false;
    focus_ = -1;
    // Um texto por campo (o número de campos depende do tipo da luz).
    fieldTexts_[static_cast<int>(EditTab::Light)] = lightTexts(i);
    composeNeeded_ = true;
}

void Application::applyLight() {
    if (light_ < 0) {
        return;
    }
    std::vector<std::string> f = fieldTexts_[static_cast<int>(EditTab::Light)];
    if (!lightEdited_) {
        f = lightTexts(light_);
    }
    std::vector<float> v(f.size(), 0.0f);
    for (int k = 0; k < (int)f.size(); k++) {
        if (!parseNumber(f[k], v[k])) {
            showToast("CAMPO DA LUZ INVALIDO");
            return;
        }
    }

    // Confere tudo antes de mexer na luz (as mesmas regras das classes de luz).
    const Color intensidade(v[0], v[1], v[2]);
    if (v[0] < 0.0f || v[1] < 0.0f || v[2] < 0.0f) {
        showToast("A INTENSIDADE NAO PODE SER NEGATIVA");
        return;
    }
    const LightKind tipo = scene_.lightKind(light_);
    if (tipo == LightKind::Directional && Vector3(v[3], v[4], v[5]).length() < 1e-6f) {
        showToast("A DIRECAO NAO PODE SER NULA");
        return;
    }
    if (tipo == LightKind::Spot) {
        if (Vector3(v[6], v[7], v[8]).length() < 1e-6f) {
            showToast("A DIRECAO NAO PODE SER NULA");
            return;
        }
        if (v[9] < 0.0f || v[10] < v[9] || v[10] >= 180.0f) {
            showToast("PRECISA 0 <= INTERNO <= EXTERNO < 180");
            return;
        }
    }

    try {
        if (scene_.ambientLight(light_) != nullptr) {
            scene_.ambientLight(light_)->setIntensity(intensidade);
        }
        if (scene_.directionalLight(light_) != nullptr) {
            scene_.directionalLight(light_)->setDirectionToLight(Vector3(v[3], v[4], v[5]));
            scene_.directionalLight(light_)->setIntensity(intensidade);
        }
        if (scene_.pointLight(light_) != nullptr) {
            scene_.pointLight(light_)->setPosition(Vector3(v[3], v[4], v[5]));
            scene_.pointLight(light_)->setIntensity(intensidade);
        }
        if (scene_.spotLight(light_) != nullptr) {
            SpotLight* spot = scene_.spotLight(light_);
            spot->setPosition(Vector3(v[3], v[4], v[5]));
            spot->setDirection(Vector3(v[6], v[7], v[8]));
            // Graus -> radianos: rad = graus * pi / 180.
            spot->setCutoffs(v[9] * PI / 180.0f, v[10] * PI / 180.0f);
            spot->setIntensity(intensidade);
        }
    } catch (const std::invalid_argument&) {
        showToast("VALOR INVALIDO PARA A LUZ");
        return;
    }
    lightEdited_ = false;
    std::cout << "Luz " << scene_.lightName(light_) << " alterada\n";
    showToast("LUZ ALTERADA: " + scene_.lightName(light_));
    dirty_ = true;
    quickRender_ = true;
}
