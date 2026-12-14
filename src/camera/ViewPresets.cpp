#include "camera/ViewPresets.h"

#include <cmath>
#include <stdexcept>

namespace {

constexpr float kFocalDistance = 2.0f;
constexpr float kHalfWindow = 1.0f;

Camera makeCamera(const Vector3& target, const Vector3& direction, float distance) {
    if (!(distance > 0.0f)) {
        throw std::invalid_argument("ViewPresets: a distância deve ser positiva");
    }
    // direction aponta do alvo para a câmera.
    const Vector3 eye = target + direction.normalized() * distance;
    return Camera(eye, target, Vector3(0.0f, 1.0f, 0.0f), kFocalDistance,
                  {-kHalfWindow, kHalfWindow, -kHalfWindow, kHalfWindow});
}

}  // namespace

namespace ViewPresets {

Camera onePoint(const Vector3& target, float distance) {
    return makeCamera(target, Vector3(0.0f, 0.0f, 1.0f), distance);
}

Camera twoPoint(const Vector3& target, float distance) {
    return makeCamera(target, Vector3(1.0f, 0.0f, 1.0f), distance);
}

Camera threePoint(const Vector3& target, float distance) {
    return makeCamera(target, Vector3(1.0f, 1.0f, 1.0f), distance);
}

}  // namespace ViewPresets
