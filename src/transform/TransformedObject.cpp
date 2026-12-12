#include "transform/TransformedObject.h"

TransformedObject::TransformedObject(const Object& object, const Matrix4& objectToWorld)
    : object_(object), objectToWorld_(objectToWorld), worldToObject_(objectToWorld.inverse()) {}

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
    hit.normal = objectToWorld_.transformNormal(localHit.normal);
    hit.object = this;
    return true;
}
