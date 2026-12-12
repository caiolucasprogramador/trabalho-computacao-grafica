#pragma once

#include "lights/Light.h"

class AmbientLight : public Light {
public:
    explicit AmbientLight(const Color& intensity);

    LightSample sample(const Vector3& point) const override;

private:
    Color intensity_;
};
