#pragma once

#include "core/Vector3.h"

#include <array>
#include <cstddef>

struct Quaternion;

class Matrix4 {
public:
    Matrix4();
    explicit Matrix4(const std::array<float, 16>& values);

    static Matrix4 identity();
    static Matrix4 translation(const Vector3& offset);
    static Matrix4 scale(const Vector3& factors);
    static Matrix4 rotationX(float angleRadians);
    static Matrix4 rotationY(float angleRadians);
    static Matrix4 rotationZ(float angleRadians);
    static Matrix4 rotationAxis(const Vector3& axis, float angleRadians);
    static Matrix4 rotation(const Quaternion& quaternion);
    static Matrix4 shear(float xy, float xz, float yx, float yz, float zx, float zy);
    static Matrix4 reflection(const Vector3& planePoint, const Vector3& planeNormal);

    float operator()(std::size_t row, std::size_t column) const;
    Matrix4 operator*(const Matrix4& other) const;
    Matrix4 transposed() const;
    Matrix4 inverse() const;

    Vector3 transformPoint(const Vector3& point) const;
    Vector3 transformVector(const Vector3& vector) const;
    Vector3 transformNormal(const Vector3& normal) const;

    // Leva a caixa [minimo, maximo] por esta matriz: transforma os 8 cantos e
    // devolve a menor caixa (alinhada aos eixos) que os contém.
    void transformBox(Vector3& minimo, Vector3& maximo) const;

private:
    std::array<float, 16> values_;
};
