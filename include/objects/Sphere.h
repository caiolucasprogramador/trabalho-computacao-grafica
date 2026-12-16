#pragma once

#include "core/Vector3.h"
#include "objects/Object.h"

class Sphere : public Object {
public:
    // Dá erro (std::invalid_argument) se o raio não for positivo.
    // O material não é copiado: guardamos só o endereço.
    Sphere(const Vector3& center, float radius, const Material* material);

    bool intersect(const Ray& ray, float tMin, float tMax,
                   HitRecord& hit) const override;
    bool bounds(Vector3& minimo, Vector3& maximo) const override;

    const Vector3& center() const { return center_; }
    float radius() const { return radius_; }
    const Material* material() const { return material_; }

private:
    Vector3 center_;
    float radius_;
    const Material* material_;
};
