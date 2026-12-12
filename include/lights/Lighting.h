#pragma once

#include "core/Color.h"
#include "core/HitRecord.h"
#include "lights/Light.h"
#include "objects/Object.h"

#include <vector>

class Lighting {
public:
    static bool isOccluded(const HitRecord& hit, const LightSample& light,
                           const std::vector<const Object*>& objects,
                           float epsilon = 1e-4f);

    static Color shade(const HitRecord& hit, const Vector3& viewDirection,
                       const std::vector<const Light*>& lights,
                       const std::vector<const Object*>& objects,
                       float shadowEpsilon = 1e-4f);
};
