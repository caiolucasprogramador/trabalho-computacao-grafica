#pragma once

#include "lights/Light.h"

class PointLight : public Light {
public:
    PointLight(const Vector3& position, const Color& intensity);

    LightSample sample(const Vector3& point) const override;
    const Vector3& position() const { return position_; }

private:
    Vector3 position_;
    Color intensity_;
};
