#include "ui/Application.h"

#include <algorithm>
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
}

const Image& Application::frame(const MoveInput& input, float seconds) {
    const float dt = std::min(seconds, kMaxFrameSeconds);  // um quadro lento não vira um salto
    const bool moving = input.any();
    if (observer_.update(view_.camera(), input, dt)) {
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

    // 3) A faixa de botões de cima (modos e zoom).
    ControlPanel::draw(cena, view_.mode());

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
    return state;
}

void Application::onKey(char key) {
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
    }
    dirty_ = true;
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
        composeNeeded_ = true;
        return;
    }
    if (click.action == EditAction::SelectWhole || click.action == EditAction::SelectPiece) {
        wholeObject_ = click.action == EditAction::SelectWhole;
        composeNeeded_ = true;  // muda só o contorno e o painel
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

    // Todas as peças que estão sendo editadas (o objeto inteiro ou só a peça).
    const std::vector<int> editados = editedObjects();
    for (int k = 0; k < (int)editados.size(); k++) {
        EditableObject& objeto = scene_.editable(editados[k]);

        if (click.action == EditAction::Move) {
            const Vector3 delta = click.direction * moveStep_;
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
    if (click.action == EditAction::Move) {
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
