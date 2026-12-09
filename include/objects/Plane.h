#pragma once

#include "core/Vector3.h"
#include "objects/Object.h"

// Plano infinito, definido por um ponto que pertence a ele e pela sua normal.
class Plane : public Object {
public:
    // A normal não precisa ser unitária (o construtor normaliza),
    // mas não pode ser o vetor nulo: nesse caso dá erro (std::invalid_argument).
    // Enquanto a classe Material não existir, passe nullptr como material.
    Plane(const Vector3& point, const Vector3& normal, const Material* material);

    bool intersect(const Ray& ray, float tMin, float tMax,
                   HitRecord& hit) const override;

    const Vector3& point() const { return point_; }
    const Vector3& normal() const { return normal_; }
    const Material* material() const { return material_; }

private:
    Vector3 point_;
    Vector3 normal_;    // unitária
    Vector3 axisU_;     // dois eixos dentro do plano, usados para a textura
    Vector3 axisV_;
    const Material* material_;
};
