#pragma once

#include "core/Vector3.h"
#include "objects/Object.h"

// Cone fechado (com a tampa da base).
// Fica definido pelo centro da base, pela direção do eixo (da base para a ponta),
// pela altura e pelo raio da base. A ponta (vértice) fica em base + eixo * altura.
class Cone : public Object {
public:
    // O eixo não precisa ser unitário (o construtor normaliza), mas não pode
    // ser nulo; altura e raio precisam ser positivos. Senão dá erro
    // (std::invalid_argument). O material não é copiado: guardamos só o endereço.
    Cone(const Vector3& baseCenter, const Vector3& axis, float height,
         float radius, const Material* material);

    bool intersect(const Ray& ray, float tMin, float tMax,
                   HitRecord& hit) const override;
    bool bounds(Vector3& minimo, Vector3& maximo) const override;

    const Vector3& baseCenter() const { return baseCenter_; }
    const Vector3& apex() const { return apex_; }
    const Vector3& axis() const { return axis_; }
    float height() const { return height_; }
    float radius() const { return radius_; }
    const Material* material() const { return material_; }

private:
    // Só a parte inclinada, sem a tampa da base.
    bool intersectSide(const Ray& ray, float tMin, float tMax, HitRecord& hit) const;

    Vector3 baseCenter_;
    Vector3 apex_;      // a ponta do cone
    Vector3 axis_;      // unitário, da base para a ponta
    float height_;
    float radius_;
    Vector3 axisU_;     // dois eixos perpendiculares ao eixo, usados para a textura
    Vector3 axisV_;
    const Material* material_;
};
