#pragma once

#include "lights/Light.h"

class SpotLight : public Light {
public:
    // direction points from the source into the scene; cutoff angles are radians.
    SpotLight(const Vector3& position, const Vector3& direction,
              float innerCutoffRadians, float outerCutoffRadians,
              const Color& intensity);

    LightSample sample(const Vector3& point) const override;

    // Usados pela interface (aba LUZES). Os "set" validam como o construtor e,
    // se o valor for inválido, lançam std::invalid_argument sem mudar nada.
    // Os ângulos são medidos a partir do eixo do cone (meio ângulo de abertura):
    // dentro do interno a luz é cheia; entre o interno e o externo ela vai
    // enfraquecendo; fora do externo não ilumina.
    const Vector3& position() const { return position_; }
    const Vector3& direction() const { return direction_; }
    float innerCutoff() const { return innerCutoffRadians_; }
    float outerCutoff() const { return outerCutoffRadians_; }
    const Color& intensity() const { return intensity_; }
    void setPosition(const Vector3& position) { position_ = position; }
    void setDirection(const Vector3& direction);
    void setCutoffs(float innerCutoffRadians, float outerCutoffRadians);
    void setIntensity(const Color& intensity);

private:
    Vector3 position_;
    Vector3 direction_;
    float innerCutoffRadians_;
    float outerCutoffRadians_;
    Color intensity_;
};
