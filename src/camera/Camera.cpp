#include "camera/Camera.h"

#include <cmath>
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
    viewDistance_ = backward.length();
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

void Camera::setOblique(float angleRadians, float depthScale) {
    if (!(depthScale > 0.0f)) {
        throw std::invalid_argument("Camera: a escala de profundidade deve ser positiva");
    }
    obliqueAngle_ = angleRadians;
    obliqueScale_ = depthScale;
    projection_ = Projection::Oblique;
}

void Camera::translate(const Vector3& delta) {
    eye_ = eye_ + delta;
    at_ = at_ + delta;
}

void Camera::zoom(float factor) {
    if (!(factor > 0.0f)) {
        throw std::invalid_argument("Camera: o fator de zoom deve ser positivo");
    }

    const float centerX = (window_.xmin + window_.xmax) * 0.5f;
    const float centerY = (window_.ymin + window_.ymax) * 0.5f;
    const float halfWidth = (window_.xmax - window_.xmin) * 0.5f / factor;
    const float halfHeight = (window_.ymax - window_.ymin) * 0.5f / factor;

    // setWindow rejeita a janela se um fator extremo a fizer colapsar.
    setWindow({centerX - halfWidth, centerX + halfWidth,
               centerY - halfHeight, centerY + halfHeight});
}

Ray Camera::generateRay(int px, int py, int width, int height) const {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("Camera: largura e altura da imagem devem ser positivas");
    }

    const float pixelWidth = (window_.xmax - window_.xmin) / static_cast<float>(width);
    const float pixelHeight = (window_.ymax - window_.ymin) / static_cast<float>(height);

    const float x = window_.xmin + (static_cast<float>(px) + 0.5f) * pixelWidth;
    // py cresce para baixo na imagem, y cresce para cima na janela.
    const float y = window_.ymax - (static_cast<float>(py) + 0.5f) * pixelHeight;

    if (projection_ == Projection::Orthographic) {
        // Raios paralelos: a origem desliza pelo plano da janela, a direção é fixa.
        return {eye_ + u_ * x + v_ * y, -w_};
    }

    if (projection_ == Projection::Oblique) {
        // Um ponto à profundidade t (medida a partir do plano de At) deve aparecer
        // deslocado s*t*(cos, sen) na janela; por isso o projetor é inclinado para o
        // lado oposto desse deslocamento.
        const Vector3 shift = (u_ * std::cos(obliqueAngle_) + v_ * std::sin(obliqueAngle_)) * obliqueScale_;
        const Vector3 direction = (-w_ - shift).normalized();
        // O raio passa pelo ponto (x, y) do plano de At e é recuado até o plano do Eye.
        const Vector3 onReferencePlane = eye_ + u_ * x + v_ * y - w_ * viewDistance_;
        const float forward = -direction.dot(w_);
        return {onReferencePlane - direction * (viewDistance_ / forward), direction};
    }

    const Vector3 direction = u_ * x + v_ * y - w_ * focalDistance_;
    return {eye_, direction.normalized()};
}
