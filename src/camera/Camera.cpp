#include "camera/Camera.h"

#include <stdexcept>

namespace {
constexpr float kEpsilon = 1e-6f;
}

Camera::Camera(const Vector3& eye, const Vector3& at, const Vector3& up,
               float focalDistance, const Window& window) {
    lookAt(eye, at, up);
    setFocalDistance(focalDistance);
    setWindow(window);
}

void Camera::lookAt(const Vector3& eye, const Vector3& at, const Vector3& up) {
    const Vector3 backward = eye - at;
    if (backward.length() < kEpsilon) {
        throw std::invalid_argument("Camera: Eye e At coincidem");
    }

    const Vector3 w = backward.normalized();
    const Vector3 right = up.normalized().cross(w);
    if (right.length() < kEpsilon) {
        throw std::invalid_argument("Camera: Up nulo ou paralelo à direção de visada");
    }

    // Só altera o estado depois de validar tudo.
    eye_ = eye;
    at_ = at;
    up_ = up;
    w_ = w;
    u_ = right.normalized();
    v_ = w_.cross(u_);
}

void Camera::setFocalDistance(float d) {
    if (!(d > 0.0f)) {
        throw std::invalid_argument("Camera: a distância focal deve ser positiva");
    }
    focalDistance_ = d;
}

void Camera::setWindow(const Window& window) {
    if (!(window.xmin < window.xmax) || !(window.ymin < window.ymax)) {
        throw std::invalid_argument("Camera: janela vazia ou invertida");
    }
    window_ = window;
}

Ray Camera::generateRay(int px, int py, int width, int height) const {
    const float pixelWidth = (window_.xmax - window_.xmin) / static_cast<float>(width);
    const float pixelHeight = (window_.ymax - window_.ymin) / static_cast<float>(height);

    const float x = window_.xmin + (static_cast<float>(px) + 0.5f) * pixelWidth;
    // py cresce para baixo na imagem, y cresce para cima na janela.
    const float y = window_.ymax - (static_cast<float>(py) + 0.5f) * pixelHeight;

    const Vector3 direction = u_ * x + v_ * y - w_ * focalDistance_;
    return {eye_, direction.normalized()};
}
