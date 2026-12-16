#pragma once

#include "lights/Light.h"

class DirectionalLight : public Light {
public:
    // directionToLight aponta do ponto da superfície para a fonte distante.
    DirectionalLight(const Vector3& directionToLight, const Color& intensity);

    LightSample sample(const Vector3& point) const override;

    // Usados pela interface (aba LUZES). Os "set" validam como o construtor e,
    // se o valor for inválido, lançam std::invalid_argument sem mudar nada.
    const Vector3& directionToLight() const { return directionToLight_; }
    const Color& intensity() const { return intensity_; }
    void setDirectionToLight(const Vector3& directionToLight);
    void setIntensity(const Color& intensity);

private:
    Vector3 directionToLight_;
    Color intensity_;
};
