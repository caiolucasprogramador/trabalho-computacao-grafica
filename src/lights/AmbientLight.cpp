#include "lights/AmbientLight.h"

#include <cmath>
#include <stdexcept>

AmbientLight::AmbientLight(const Color& intensity) : intensity_(intensity) {
    if (intensity.r < 0.0f || intensity.g < 0.0f || intensity.b < 0.0f ||
        !std::isfinite(intensity.r) || !std::isfinite(intensity.g) ||
        !std::isfinite(intensity.b)) {
        throw std::invalid_argument("AmbientLight: a intensidade deve ser finita e não negativa");
    }
}

void AmbientLight::setIntensity(const Color& intensity) {
    if (intensity.r < 0.0f || intensity.g < 0.0f || intensity.b < 0.0f ||
        !std::isfinite(intensity.r) || !std::isfinite(intensity.g) ||
        !std::isfinite(intensity.b)) {
        throw std::invalid_argument("AmbientLight: a intensidade deve ser finita e não negativa");
    }
    intensity_ = intensity;
}

LightSample AmbientLight::sample(const Vector3&) const {
    return {{}, 0.0f, intensity_, true};
}
