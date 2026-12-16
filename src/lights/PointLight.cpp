#include "lights/PointLight.h"

#include <cmath>
#include <stdexcept>

namespace {
void validateIntensity(const Color& intensity) {
    if (intensity.r < 0.0f || intensity.g < 0.0f || intensity.b < 0.0f ||
        !std::isfinite(intensity.r) || !std::isfinite(intensity.g) ||
        !std::isfinite(intensity.b)) {
        throw std::invalid_argument("Light: a intensidade deve ser finita e não negativa");
    }
}
}

PointLight::PointLight(const Vector3& position, const Color& intensity)
    : position_(position), intensity_(intensity) {
    validateIntensity(intensity_);
}

void PointLight::setIntensity(const Color& intensity) {
    validateIntensity(intensity);
    intensity_ = intensity;
}

LightSample PointLight::sample(const Vector3& point) const {
    const Vector3 toLight = position_ - point;
    const float distance = toLight.length();
    return {distance > 0.0f ? toLight * (1.0f / distance) : Vector3(),
            distance, intensity_, false};
}
