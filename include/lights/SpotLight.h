#pragma once

#include "lights/Light.h"

class SpotLight : public Light {
public:
    // direction points from the source into the scene; cutoff angles are radians.
    SpotLight(const Vector3& position, const Vector3& direction,
              float innerCutoffRadians, float outerCutoffRadians,
              const Color& intensity);

    LightSample sample(const Vector3& point) const override;

private:
    Vector3 position_;
    Vector3 direction_;
    float innerCutoffRadians_;
    float outerCutoffRadians_;
    Color intensity_;
};
