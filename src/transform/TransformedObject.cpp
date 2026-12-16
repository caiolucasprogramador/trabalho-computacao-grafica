#include "transform/TransformedObject.h"

TransformedObject::TransformedObject(const Object& object, const Matrix4& objectToWorld)
    : object_(object), objectToWorld_(objectToWorld), worldToObject_(objectToWorld.inverse()),
      normalMatrix_(worldToObject_.transposed()) {}

bool TransformedObject::intersect(const Ray& ray, float tMin, float tMax,
                                  HitRecord& hit) const {
    const Ray localRay{worldToObject_.transformPoint(ray.origin),
                       worldToObject_.transformVector(ray.direction)};
    HitRecord localHit;
    if (!object_.intersect(localRay, tMin, tMax, localHit)) {
        return false;
    }

    hit = localHit;
    hit.point = ray.at(localHit.t);
    // Normais se transformam pela inversa transposta, (M^-1)^T, que já está pronta.
    hit.normal = normalMatrix_.transformVector(localHit.normal).normalized();
    hit.object = this;
    return true;
}

bool TransformedObject::bounds(Vector3& minimo, Vector3& maximo) const {
    if (!object_.bounds(minimo, maximo)) {
        return false;
    }
    objectToWorld_.transformBox(minimo, maximo);
    return true;
}
