#pragma once

#include "core/Vector3.h"

struct Ray {
    Vector3 origin;
    Vector3 direction;  // unitária

    Vector3 at(float t) const { return origin + direction * t; }
};
