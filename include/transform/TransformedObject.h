#pragma once

#include "objects/Object.h"
#include "transform/Matrix4.h"

class TransformedObject : public Object {
public:
    TransformedObject(const Object& object, const Matrix4& objectToWorld);

    bool intersect(const Ray& ray, float tMin, float tMax,
                   HitRecord& hit) const override;
    bool bounds(Vector3& minimo, Vector3& maximo) const override;

    const Object& object() const { return object_; }
    const Matrix4& transform() const { return objectToWorld_; }

private:
    const Object& object_;
    Matrix4 objectToWorld_;
    Matrix4 worldToObject_;
    // Matriz das normais: (M^-1)^T. Calculada uma vez no construtor, para não
    // inverter a matriz a cada interseção.
    Matrix4 normalMatrix_;
};
