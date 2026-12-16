#pragma once

#include "lights/Light.h"

class AmbientLight : public Light {
public:
    explicit AmbientLight(const Color& intensity);

    LightSample sample(const Vector3& point) const override;

    // Usados pela interface (aba LUZES). setIntensity valida como o construtor.
    const Color& intensity() const { return intensity_; }
    void setIntensity(const Color& intensity);

private:
    Color intensity_;
};
