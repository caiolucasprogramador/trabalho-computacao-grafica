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
    fieldTexts_[static_cast<int>(EditTab::Rotate)] = {"0", "1", "0", "15"};  // eixo y, 15 graus
    fieldTexts_[static_cast<int>(EditTab::Scale)] = {"1", "1", "1"};
    fieldTexts_[static_cast<int>(EditTab::Shear)] = {"0", "0", "0", "0", "0", "0"};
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

    // 3) A faixa de botões de cima (modos e zoom) e a barra de status de baixo.
    ControlPanel::draw(cena, view_.mode(), hover_);
    drawStatusBar(cena);

    // 4) O quadro: a cena à esquerda e o painel de edição à direita.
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
    state.focusField = focus_;
    if (selected_ < 0) {
        return state;
    }

    const EditableObject& objeto = scene_.editable(selected_);
    state.hasSelection = true;
    state.name = selectedName_;
    state.groupSize = static_cast<int>(scene_.groupOf(selected_).size());
    // O ponto clicado acompanha o objeto: soma o quanto ele andou desde o clique.
    state.point = pick_.hit.point + (objeto.totalOffset() - offsetAtPick_);
    state.normal = pick_.hit.normal;
    state.distance = pick_.hit.t;
    state.offset = objeto.totalOffset();
    state.isMirror = objeto.mirrorOriginal() != nullptr;
    state.color = chosenColor_;
    state.hasOwnColor = objeto.hasOwnColor();
    if (objeto.hasOwnColor()) {
        state.colorIndex = EditPanel::paletteIndex(objeto.color());
    }
    state.inheritsColor = !objeto.hasOwnColor() && objeto.paintMaterial() != nullptr;

    state.hasTransform = objeto.hasLinear();
    state.fieldText = fieldTexts_[static_cast<int>(tab_)];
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
    moveEdited_ = false;
    focus_ = -1;
    draggingChannel_ = -1;
    // Os campos de giro, escala e cisalhamento voltam aos valores iniciais.
    fieldTexts_[static_cast<int>(EditTab::Rotate)] = {"0", "1", "0", "15"};
    fieldTexts_[static_cast<int>(EditTab::Scale)] = {"1", "1", "1"};
    fieldTexts_[static_cast<int>(EditTab::Shear)] = {"0", "0", "0", "0", "0", "0"};
    std::cout << "Cena resetada: tudo voltou ao lugar e à cor original\n";
    showToast("CENA RESETADA");
    composeNeeded_ = true;
}

void Application::applyEdit(const EditClick& click) {
    if (click.action == EditAction::SetStep) {
        moveStep_ = click.step;
        composeNeeded_ = true;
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

    if (click.action == EditAction::SetTab) {
        setTab(click.tab);
        return;
    }
    if (click.action == EditAction::FocusField) {
        if (click.field < 0 || click.field >= EditPanel::fieldCount(tab_)) {
            return;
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

    // Rotação (quatérnio), escala e cisalhamento: viram uma matriz aplicada ao objeto.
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
        if (applyLinearToEdited(Matrix4::rotation(q), "Girou " + formatField(graus) + " graus")) {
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
        if (applyLinearToEdited(Matrix4::scale(Vector3(sx, sy, sz)), "Escalou")) {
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
        if (applyLinearToEdited(Matrix4::shear(v[0], v[1], v[2], v[3], v[4], v[5]), "Cisalhou")) {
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
        offsetAtPick_ = scene_.editable(selected_).totalOffset();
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
    focus_ = -1;
    moveEdited_ = false;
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
        return;
    }
    if (key == '\n') {  // Enter: aplica o que a aba pede
        focus_ = -1;
        applyCurrentTab();
        return;
    }
    if (key == '\t') {  // Tab: próximo campo
        focus_ = (focus_ + 1) % EditPanel::fieldCount(tab_);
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
        case EditTab::Color: return;
    }
    applyEdit(click);
}

bool Application::applyLinearToEdited(const Matrix4& transform, const std::string& what) {
    const Vector3 pivot = selectionCenter();  // calculado antes: o mesmo para todas as peças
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
