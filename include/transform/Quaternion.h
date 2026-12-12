#pragma once

#include "core/Vector3.h"

struct Quaternion {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 1.0f;

    Quaternion() = default;
    Quaternion(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}

    static Quaternion fromAxisAngle(const Vector3& axis, float angleRadians);

    float length() const;
    Quaternion normalized() const;
    Quaternion conjugate() const;
    Quaternion operator*(const Quaternion& other) const;
    Vector3 rotate(const Vector3& vector) const;
};
