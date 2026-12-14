#include "ui/Application.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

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

    // Imagem grosseira enquanto anda; ao parar, uma passada completa.
    const bool needsFinal = lastWasCoarse_ && !moving;
    if (dirty_ || needsFinal || image_.pixels.empty()) {
        const bool coarse = moving;
        image_ = Renderer::render(scene_, view_.camera(), size_, size_,
                                  coarse ? kMovingStep : 1);
        ControlPanel::draw(image_, view_.mode());
        lastWasCoarse_ = coarse;
        dirty_ = false;  // andando, o observador volta a marcar; parado, a imagem final está pronta
    }
    return image_;
}

void Application::onKey(char key) {
    if (key >= '1' && key < '1' + 8) {
        apply(ControlPanel::buttonClick(key - '1'));
    } else if (key == '+') {
        apply({PanelClick::Kind::ZoomIn, ViewMode::Perspective});
    } else if (key == '-') {
        apply({PanelClick::Kind::ZoomOut, ViewMode::Perspective});
    }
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

void Application::onClick(double mouseX, double mouseY, int windowWidth, int windowHeight) {
    int px = 0;
    int py = 0;
    if (mouseToPixel(mouseX, mouseY, windowWidth, windowHeight, size_, size_, px, py)) {
        clickPixel(px, py);
    }
}

void Application::clickPixel(int px, int py) {
    PanelClick click;
    if (ControlPanel::hit(px, py, size_, click)) {
        apply(click);
        return;
    }

    const PickResult result = picker_.pick(view_.camera(), px, py, size_, size_);
    selectedName_ = result.found ? result.name : "";
    pickText_ = Picker::describe(result);
    std::cout << "Pick no pixel (" << px << ", " << py << ")\n" << pickText_ << "\n\n";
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
