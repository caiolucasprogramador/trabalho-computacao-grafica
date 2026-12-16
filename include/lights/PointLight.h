#pragma once

#include "lights/Light.h"

class PointLight : public Light {
public:
    PointLight(const Vector3& position, const Color& intensity);

    LightSample sample(const Vector3& point) const override;
    const Vector3& position() const { return position_; }

    // Usados pela interface (aba LUZES). setIntensity valida como o construtor.
    const Color& intensity() const { return intensity_; }
    void setPosition(const Vector3& position) { position_ = position; }
    void setIntensity(const Color& intensity);

private:
    Vector3 position_;
    Color intensity_;
};
