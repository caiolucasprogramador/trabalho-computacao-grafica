#include "lights/SpotLight.h"

#include <cmath>
#include <stdexcept>

SpotLight::SpotLight(const Vector3& position, const Vector3& direction,
                     float innerCutoffRadians, float outerCutoffRadians,
                     const Color& intensity)
    : position_(position), direction_(direction.normalized()),
      innerCutoffRadians_(innerCutoffRadians),
      outerCutoffRadians_(outerCutoffRadians), intensity_(intensity) {
    constexpr float pi = 3.14159265358979323846f;
    if (direction.length() == 0.0f ||
        !std::isfinite(innerCutoffRadians_) ||
        !std::isfinite(outerCutoffRadians_) ||
        innerCutoffRadians_ < 0.0f ||
        outerCutoffRadians_ < innerCutoffRadians_ ||
        outerCutoffRadians_ >= pi) {
        throw std::invalid_argument("SpotLight: direção ou ângulos inválidos");
    }
    if (intensity.r < 0.0f || intensity.g < 0.0f || intensity.b < 0.0f ||
        !std::isfinite(intensity.r) || !std::isfinite(intensity.g) ||
        !std::isfinite(intensity.b)) {
        throw std::invalid_argument("SpotLight: intensidade inválida");
    }
}

void SpotLight::setDirection(const Vector3& direction) {
    if (direction.length() == 0.0f) {
        throw std::invalid_argument("SpotLight: a direção não pode ser nula");
    }
    direction_ = direction.normalized();
}

void SpotLight::setCutoffs(float innerCutoffRadians, float outerCutoffRadians) {
    const float pi = 3.14159265f;
    // As mesmas regras do construtor: 0 <= interno <= externo < 180 graus.
    if (!std::isfinite(innerCutoffRadians) || !std::isfinite(outerCutoffRadians) ||
        innerCutoffRadians < 0.0f || outerCutoffRadians < innerCutoffRadians ||
        outerCutoffRadians >= pi) {
        throw std::invalid_argument("SpotLight: ângulos inválidos");
    }
    innerCutoffRadians_ = innerCutoffRadians;
    outerCutoffRadians_ = outerCutoffRadians;
}

void SpotLight::setIntensity(const Color& intensity) {
    if (intensity.r < 0.0f || intensity.g < 0.0f || intensity.b < 0.0f ||
        !std::isfinite(intensity.r) || !std::isfinite(intensity.g) ||
        !std::isfinite(intensity.b)) {
        throw std::invalid_argument("SpotLight: intensidade inválida");
    }
    intensity_ = intensity;
}

LightSample SpotLight::sample(const Vector3& point) const {
    const Vector3 toLight = position_ - point;
    const float distance = toLight.length();
    if (distance == 0.0f) {
        return {{}, 0.0f, {}, false};
    }
    const Vector3 directionToLight = toLight * (1.0f / distance);
    const float cosine = (-directionToLight).dot(direction_);
    const float outerCosine = std::cos(outerCutoffRadians_);
    const float innerCosine = std::cos(innerCutoffRadians_);
    float attenuation = 0.0f;
    if (cosine >= innerCosine) {
        attenuation = 1.0f;
    } else if (cosine > outerCosine && innerCosine > outerCosine) {
        attenuation = (cosine - outerCosine) / (innerCosine - outerCosine);
    }
    return {directionToLight, distance, intensity_ * attenuation, false};
}
