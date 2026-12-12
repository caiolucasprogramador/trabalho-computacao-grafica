#include "transform/Quaternion.h"

#include <cmath>
#include <stdexcept>

Quaternion Quaternion::fromAxisAngle(const Vector3& axis, float angleRadians) {
    const float axisLength = axis.length();
    if (axisLength == 0.0f || !std::isfinite(angleRadians)) {
        throw std::invalid_argument("Quaternion: eixo e ângulo inválidos");
    }

    const Vector3 unitAxis = axis * (1.0f / axisLength);
    const float halfAngle = angleRadians * 0.5f;
    const float sine = std::sin(halfAngle);
    return {unitAxis.x * sine, unitAxis.y * sine, unitAxis.z * sine,
            std::cos(halfAngle)};
}

float Quaternion::length() const {
    return std::sqrt(x * x + y * y + z * z + w * w);
}

Quaternion Quaternion::normalized() const {
    const float magnitude = length();
    if (magnitude == 0.0f) {
        throw std::invalid_argument("Quaternion: não é possível normalizar o quaternion nulo");
    }
    return {x / magnitude, y / magnitude, z / magnitude, w / magnitude};
}

Quaternion Quaternion::conjugate() const {
    return {-x, -y, -z, w};
}

Quaternion Quaternion::operator*(const Quaternion& other) const {
    return {
        w * other.x + x * other.w + y * other.z - z * other.y,
        w * other.y - x * other.z + y * other.w + z * other.x,
        w * other.z + x * other.y - y * other.x + z * other.w,
        w * other.w - x * other.x - y * other.y - z * other.z
    };
}

Vector3 Quaternion::rotate(const Vector3& vector) const {
    const Quaternion unit = normalized();
    const Vector3 qVector(unit.x, unit.y, unit.z);
    const Vector3 twiceCross = qVector.cross(vector) * 2.0f;
    return vector + twiceCross * unit.w + qVector.cross(twiceCross);
}
