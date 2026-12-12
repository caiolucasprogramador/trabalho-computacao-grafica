#include "lights/Lighting.h"

#include "materials/Material.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

bool Lighting::isOccluded(const HitRecord& hit, const LightSample& light,
                          const std::vector<const Object*>& objects, float epsilon) {
    if (epsilon <= 0.0f || !std::isfinite(epsilon)) {
        throw std::invalid_argument("Lighting: epsilon de sombra deve ser positivo e finito");
    }
    if (light.ambient || light.direction.length() == 0.0f ||
        light.distance <= epsilon) {
        return false;
    }

    const Vector3 direction = light.direction.normalized();
    const float side = direction.dot(hit.normal) >= 0.0f ? 1.0f : -1.0f;
    const Ray shadowRay{hit.point + hit.normal * (side * epsilon), direction};
    const float maxDistance = std::isfinite(light.distance)
                                  ? light.distance - epsilon
                                  : light.distance;
    if (maxDistance <= epsilon) {
        return false;
    }

    HitRecord blocker;
    for (const Object* object : objects) {
        if (object != nullptr && object->intersect(shadowRay, epsilon, maxDistance, blocker)) {
            return true;
        }
    }
    return false;
}

Color Lighting::shade(const HitRecord& hit, const Vector3& viewDirection,
                      const std::vector<const Light*>& lights,
                      const std::vector<const Object*>& objects, float shadowEpsilon) {
    if (hit.material == nullptr) {
        throw std::invalid_argument("Lighting: a interseção não possui material");
    }

    const Vector3 normal = hit.normal.normalized();
    const Vector3 view = viewDirection.normalized();
    Color result;
    for (const Light* light : lights) {
        if (light == nullptr) {
            continue;
        }
        const LightSample sample = light->sample(hit.point);
        if (sample.ambient) {
            result = result + hit.material->ambientAt(hit.u, hit.v) * sample.intensity;
            continue;
        }
        if (sample.intensity.r == 0.0f && sample.intensity.g == 0.0f &&
            sample.intensity.b == 0.0f) {
            continue;
        }
        const Vector3 toLight = sample.direction.normalized();
        const float diffuseFactor = std::max(0.0f, normal.dot(toLight));
        if (diffuseFactor == 0.0f || isOccluded(hit, sample, objects, shadowEpsilon)) {
            continue;
        }

        result = result + hit.material->diffuseAt(hit.u, hit.v) *
                              sample.intensity * diffuseFactor;
        const Vector3 reflected = normal * (2.0f * normal.dot(toLight)) - toLight;
        const float specularFactor =
            std::pow(std::max(0.0f, reflected.dot(view)), hit.material->shininess());
        result = result + hit.material->specular() * sample.intensity * specularFactor;
    }
    return result;
}
