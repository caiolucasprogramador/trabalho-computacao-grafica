#include "transform/Matrix4.h"

#include "transform/Quaternion.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

Matrix4::Matrix4()
    : values_{1.0f, 0.0f, 0.0f, 0.0f,
              0.0f, 1.0f, 0.0f, 0.0f,
              0.0f, 0.0f, 1.0f, 0.0f,
              0.0f, 0.0f, 0.0f, 1.0f} {}

Matrix4::Matrix4(const std::array<float, 16>& values) : values_(values) {}

Matrix4 Matrix4::identity() {
    return Matrix4();
}

Matrix4 Matrix4::translation(const Vector3& offset) {
    return Matrix4({1.0f, 0.0f, 0.0f, offset.x,
                    0.0f, 1.0f, 0.0f, offset.y,
                    0.0f, 0.0f, 1.0f, offset.z,
                    0.0f, 0.0f, 0.0f, 1.0f});
}

Matrix4 Matrix4::scale(const Vector3& factors) {
    return Matrix4({factors.x, 0.0f, 0.0f, 0.0f,
                    0.0f, factors.y, 0.0f, 0.0f,
                    0.0f, 0.0f, factors.z, 0.0f,
                    0.0f, 0.0f, 0.0f, 1.0f});
}

Matrix4 Matrix4::rotationX(float angleRadians) {
    const float cosine = std::cos(angleRadians);
    const float sine = std::sin(angleRadians);
    return Matrix4({1.0f, 0.0f, 0.0f, 0.0f,
                    0.0f, cosine, -sine, 0.0f,
                    0.0f, sine, cosine, 0.0f,
                    0.0f, 0.0f, 0.0f, 1.0f});
}

Matrix4 Matrix4::rotationY(float angleRadians) {
    const float cosine = std::cos(angleRadians);
    const float sine = std::sin(angleRadians);
    return Matrix4({cosine, 0.0f, sine, 0.0f,
                    0.0f, 1.0f, 0.0f, 0.0f,
                    -sine, 0.0f, cosine, 0.0f,
                    0.0f, 0.0f, 0.0f, 1.0f});
}

Matrix4 Matrix4::rotationZ(float angleRadians) {
    const float cosine = std::cos(angleRadians);
    const float sine = std::sin(angleRadians);
    return Matrix4({cosine, -sine, 0.0f, 0.0f,
                    sine, cosine, 0.0f, 0.0f,
                    0.0f, 0.0f, 1.0f, 0.0f,
                    0.0f, 0.0f, 0.0f, 1.0f});
}

Matrix4 Matrix4::rotationAxis(const Vector3& axis, float angleRadians) {
    return rotation(Quaternion::fromAxisAngle(axis, angleRadians));
}

Matrix4 Matrix4::rotation(const Quaternion& quaternion) {
    const Quaternion q = quaternion.normalized();
    const float xx = q.x * q.x;
    const float yy = q.y * q.y;
    const float zz = q.z * q.z;
    const float xy = q.x * q.y;
    const float xz = q.x * q.z;
    const float yz = q.y * q.z;
    const float wx = q.w * q.x;
    const float wy = q.w * q.y;
    const float wz = q.w * q.z;
    return Matrix4({
        1.0f - 2.0f * (yy + zz), 2.0f * (xy - wz), 2.0f * (xz + wy), 0.0f,
        2.0f * (xy + wz), 1.0f - 2.0f * (xx + zz), 2.0f * (yz - wx), 0.0f,
        2.0f * (xz - wy), 2.0f * (yz + wx), 1.0f - 2.0f * (xx + yy), 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    });
}

Matrix4 Matrix4::shear(float xy, float xz, float yx, float yz, float zx, float zy) {
    return Matrix4({1.0f, xy, xz, 0.0f,
                    yx, 1.0f, yz, 0.0f,
                    zx, zy, 1.0f, 0.0f,
                    0.0f, 0.0f, 0.0f, 1.0f});
}

Matrix4 Matrix4::reflection(const Vector3& planePoint, const Vector3& planeNormal) {
    if (planeNormal.length() == 0.0f) {
        throw std::invalid_argument("Matrix4: a normal do plano não pode ser nula");
    }
    const Vector3 n = planeNormal.normalized();
    Matrix4 result({
        1.0f - 2.0f * n.x * n.x, -2.0f * n.x * n.y, -2.0f * n.x * n.z, 0.0f,
        -2.0f * n.y * n.x, 1.0f - 2.0f * n.y * n.y, -2.0f * n.y * n.z, 0.0f,
        -2.0f * n.z * n.x, -2.0f * n.z * n.y, 1.0f - 2.0f * n.z * n.z, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    });
    const Vector3 offset = n * (2.0f * n.dot(planePoint));
    result.values_[3] = offset.x;
    result.values_[7] = offset.y;
    result.values_[11] = offset.z;
    return result;
}

float Matrix4::operator()(std::size_t row, std::size_t column) const {
    if (row >= 4 || column >= 4) {
        throw std::out_of_range("Matrix4: índice fora dos limites");
    }
    return values_[row * 4 + column];
}

Matrix4 Matrix4::operator*(const Matrix4& other) const {
    std::array<float, 16> result{};
    for (std::size_t row = 0; row < 4; ++row) {
        for (std::size_t column = 0; column < 4; ++column) {
            for (std::size_t k = 0; k < 4; ++k) {
                result[row * 4 + column] +=
                    values_[row * 4 + k] * other.values_[k * 4 + column];
            }
        }
    }
    return Matrix4(result);
}

Matrix4 Matrix4::transposed() const {
    std::array<float, 16> result{};
    for (std::size_t row = 0; row < 4; ++row) {
        for (std::size_t column = 0; column < 4; ++column) {
            result[row * 4 + column] = values_[column * 4 + row];
        }
    }
    return Matrix4(result);
}

Matrix4 Matrix4::inverse() const {
    float augmented[4][8]{};
    for (std::size_t row = 0; row < 4; ++row) {
        for (std::size_t column = 0; column < 4; ++column) {
            augmented[row][column] = values_[row * 4 + column];
        }
        augmented[row][row + 4] = 1.0f;
    }

    for (std::size_t column = 0; column < 4; ++column) {
        std::size_t pivot = column;
        for (std::size_t row = column + 1; row < 4; ++row) {
            if (std::fabs(augmented[row][column]) >
                std::fabs(augmented[pivot][column])) {
                pivot = row;
            }
        }
        if (std::fabs(augmented[pivot][column]) < 1e-8f) {
            throw std::invalid_argument("Matrix4: matriz singular não possui inversa");
        }
        if (pivot != column) {
            for (std::size_t k = 0; k < 8; ++k) {
                std::swap(augmented[pivot][k], augmented[column][k]);
            }
        }

        const float divisor = augmented[column][column];
        for (float& value : augmented[column]) {
            value /= divisor;
        }
        for (std::size_t row = 0; row < 4; ++row) {
            if (row == column) {
                continue;
            }
            const float factor = augmented[row][column];
            for (std::size_t k = 0; k < 8; ++k) {
                augmented[row][k] -= factor * augmented[column][k];
            }
        }
    }

    std::array<float, 16> result{};
    for (std::size_t row = 0; row < 4; ++row) {
        for (std::size_t column = 0; column < 4; ++column) {
            result[row * 4 + column] = augmented[row][column + 4];
        }
    }
    return Matrix4(result);
}

Vector3 Matrix4::transformPoint(const Vector3& point) const {
    const float x = values_[0] * point.x + values_[1] * point.y +
                    values_[2] * point.z + values_[3];
    const float y = values_[4] * point.x + values_[5] * point.y +
                    values_[6] * point.z + values_[7];
    const float z = values_[8] * point.x + values_[9] * point.y +
                    values_[10] * point.z + values_[11];
    const float w = values_[12] * point.x + values_[13] * point.y +
                    values_[14] * point.z + values_[15];
    if (std::fabs(w) < 1e-8f) {
        throw std::invalid_argument("Matrix4: ponto transformado possui coordenada w nula");
    }
    return {x / w, y / w, z / w};
}

Vector3 Matrix4::transformVector(const Vector3& vector) const {
    return {values_[0] * vector.x + values_[1] * vector.y + values_[2] * vector.z,
            values_[4] * vector.x + values_[5] * vector.y + values_[6] * vector.z,
            values_[8] * vector.x + values_[9] * vector.y + values_[10] * vector.z};
}

Vector3 Matrix4::transformNormal(const Vector3& normal) const {
    return inverse().transposed().transformVector(normal).normalized();
}

void Matrix4::transformBox(Vector3& minimo, Vector3& maximo) const {
    Vector3 novoMinimo(0.0f, 0.0f, 0.0f);
    Vector3 novoMaximo(0.0f, 0.0f, 0.0f);
    for (int canto = 0; canto < 8; ++canto) {
        const Vector3 ponto((canto & 1) ? maximo.x : minimo.x, (canto & 2) ? maximo.y : minimo.y,
                            (canto & 4) ? maximo.z : minimo.z);
        const Vector3 p = transformPoint(ponto);
        if (canto == 0) {
            novoMinimo = p;
            novoMaximo = p;
            continue;
        }
        novoMinimo = Vector3(std::fmin(novoMinimo.x, p.x), std::fmin(novoMinimo.y, p.y),
                             std::fmin(novoMinimo.z, p.z));
        novoMaximo = Vector3(std::fmax(novoMaximo.x, p.x), std::fmax(novoMaximo.y, p.y),
                             std::fmax(novoMaximo.z, p.z));
    }
    minimo = novoMinimo;
    maximo = novoMaximo;
}
