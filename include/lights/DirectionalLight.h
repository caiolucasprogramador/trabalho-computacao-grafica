#pragma once

#include "lights/Light.h"

class DirectionalLight : public Light {
public:
    // directionToLight aponta do ponto da superfície para a fonte distante.
    DirectionalLight(const Vector3& directionToLight, const Color& intensity);

    LightSample sample(const Vector3& point) const override;

private:
    Vector3 directionToLight_;
    Color intensity_;
};
