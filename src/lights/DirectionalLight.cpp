#include "lights/DirectionalLight.h"

#include <cmath>
#include <limits>
#include <stdexcept>

DirectionalLight::DirectionalLight(const Vector3& directionToLight,
                                   const Color& intensity)
    : directionToLight_(directionToLight.normalized()), intensity_(intensity) {
    if (directionToLight.length() == 0.0f) {
        throw std::invalid_argument("DirectionalLight: a direção não pode ser nula");
    }
    if (intensity.r < 0.0f || intensity.g < 0.0f || intensity.b < 0.0f ||
        !std::isfinite(intensity.r) || !std::isfinite(intensity.g) ||
        !std::isfinite(intensity.b)) {
        throw std::invalid_argument("DirectionalLight: intensidade inválida");
    }
}

void DirectionalLight::setDirectionToLight(const Vector3& directionToLight) {
    if (directionToLight.length() == 0.0f) {
        throw std::invalid_argument("DirectionalLight: a direção não pode ser nula");
    }
    directionToLight_ = directionToLight.normalized();
}

void DirectionalLight::setIntensity(const Color& intensity) {
    if (intensity.r < 0.0f || intensity.g < 0.0f || intensity.b < 0.0f ||
        !std::isfinite(intensity.r) || !std::isfinite(intensity.g) ||
        !std::isfinite(intensity.b)) {
        throw std::invalid_argument("DirectionalLight: intensidade inválida");
    }
    intensity_ = intensity;
}

LightSample DirectionalLight::sample(const Vector3&) const {
    return {directionToLight_, std::numeric_limits<float>::infinity(), intensity_, false};
}
