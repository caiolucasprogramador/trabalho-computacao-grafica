#pragma once

#include "core/Color.h"
#include "core/Vector3.h"

struct LightSample {
    Vector3 direction;
    float distance = 0.0f;
    Color intensity;
    bool ambient = false;
};

class Light {
public:
    virtual ~Light() = default;
    virtual LightSample sample(const Vector3& point) const = 0;
};
