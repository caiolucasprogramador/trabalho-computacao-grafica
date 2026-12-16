#include "render/ViewState.h"

#include "camera/ViewPresets.h"

#include <cmath>

namespace {

// Centro do pátio (x e z de 1 a 31, chão em y = 1) um pouco acima do chão.
const Vector3 kPatioCenter(16.0f, 4.0f, 16.0f);
constexpr float kFixedViewDistance = 48.0f;
constexpr float kPerspectiveHalfWindow = 1.0f;
constexpr float kFocalDistance = 2.0f;
constexpr float kPi = 3.14159265f;

Camera overviewCamera() {
    return Camera(Vector3(42.0f, 30.0f, 50.0f), kPatioCenter, Vector3(0.0f, 1.0f, 0.0f),
                  kFocalDistance,
                  {-kPerspectiveHalfWindow, kPerspectiveHalfWindow, -kPerspectiveHalfWindow,
                   kPerspectiveHalfWindow});
}

}  // namespace

ViewState::ViewState() : camera_(overviewCamera()) {}

void ViewState::reset() {
    camera_ = overviewCamera();
    zoomLevel_ = 1.0f;
    setMode(ViewMode::Perspective);
}

void ViewState::setMode(ViewMode mode) {
    mode_ = mode;
    const Vector3 up(0.0f, 1.0f, 0.0f);

    switch (mode) {
        case ViewMode::Perspective:
            camera_.setProjection(Projection::Perspective);
            break;
        case ViewMode::Orthographic:
            camera_.setProjection(Projection::Orthographic);
            break;
        case ViewMode::Cavalier:
        case ViewMode::Cabinet: {
            camera_.lookAt(kPatioCenter + Vector3(0.0f, 0.0f, kFixedViewDistance),
                           kPatioCenter, up);
            if (mode == ViewMode::Cavalier) {
                camera_.setCavalier(kPi / 4.0f);
            } else {
                camera_.setCabinet(kPi / 4.0f);
            }
            break;
        }
        case ViewMode::OnePoint:
        case ViewMode::TwoPoint:
        case ViewMode::ThreePoint: {
            const Camera preset = mode == ViewMode::OnePoint
                                      ? ViewPresets::onePoint(kPatioCenter, kFixedViewDistance)
                                  : mode == ViewMode::TwoPoint
                                      ? ViewPresets::twoPoint(kPatioCenter, kFixedViewDistance)
                                      : ViewPresets::threePoint(kPatioCenter, kFixedViewDistance);
            camera_.lookAt(preset.eye(), preset.at(), preset.up());
            camera_.setProjection(Projection::Perspective);
            break;
        }
        case ViewMode::TopDown:
            // Olhando para baixo, o "para cima" da imagem é o -z do mundo.
            camera_.lookAt(kPatioCenter + Vector3(0.0f, kFixedViewDistance, 0.0f),
                           kPatioCenter, Vector3(0.0f, 0.0f, -1.0f));
            camera_.setProjection(Projection::Orthographic);
            break;
    }
    applyWindow();
}

void ViewState::zoom(float factor) {
    camera_.zoom(factor);  // lança se factor <= 0, antes de alterarmos o nosso estado
    zoomLevel_ *= factor;
}

void ViewState::applyWindow() {
    // Em perspectiva a janela é adimensional (distância focal 2). Nas paralelas ela vale
    // em unidades do mundo: a meia-largura que a perspectiva veria no plano de At.
    const float distance = (camera_.eye() - camera_.at()).length();
    const float half = camera_.projection() == Projection::Perspective
                           ? kPerspectiveHalfWindow
                           : distance * kPerspectiveHalfWindow / kFocalDistance;
    const float scaled = half / zoomLevel_;
    camera_.setWindow({-scaled, scaled, -scaled, scaled});
}

const char* ViewState::name(ViewMode mode) {
    switch (mode) {
        case ViewMode::Perspective: return "Perspectiva";
        case ViewMode::Orthographic: return "Ortográfica";
        case ViewMode::Cavalier: return "Oblíqua cavaleira";
        case ViewMode::Cabinet: return "Oblíqua cabinet";
        case ViewMode::OnePoint: return "1 ponto de fuga";
        case ViewMode::TwoPoint: return "2 pontos de fuga";
        case ViewMode::ThreePoint: return "3 pontos de fuga";
        case ViewMode::TopDown: return "Planta (de cima)";
    }
    return "";
}

bool ViewState::parse(const std::string& text, ViewMode& mode) {
    struct Entry {
        const char* text;
        ViewMode mode;
    };
    static const Entry entries[] = {
        {"perspectiva", ViewMode::Perspective}, {"ortografica", ViewMode::Orthographic},
        {"cavaleira", ViewMode::Cavalier},      {"cabinet", ViewMode::Cabinet},
        {"1ponto", ViewMode::OnePoint},         {"2pontos", ViewMode::TwoPoint},
        {"3pontos", ViewMode::ThreePoint},      {"topo", ViewMode::TopDown},
    };
    for (const Entry& entry : entries) {
        if (text == entry.text) {
            mode = entry.mode;
            return true;
        }
    }
    return false;
}
