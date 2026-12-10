#include "objects/GeometryHelpers.h"

#include <cmath>

void perpendicularAxes(const Vector3& n, Vector3& axisA, Vector3& axisB) {
    // Pegamos um vetor auxiliar que não seja paralelo a n e usamos o produto
    // vetorial, que sempre dá um vetor perpendicular aos dois.
    Vector3 auxiliar(0.0f, 1.0f, 0.0f);
    if (std::fabs(n.y) > 0.9f) {
        auxiliar = Vector3(1.0f, 0.0f, 0.0f);  // n é quase o eixo y
    }
    axisA = auxiliar.cross(n).normalized();
    axisB = n.cross(axisA);  // já sai unitário: n e axisA são unitários e perpendiculares
}

bool intersectDisk(const Ray& ray, const Vector3& center, const Vector3& normal,
                   float radius, float tMin, float tMax, HitRecord& hit) {
    // Primeiro, a mesma conta do plano: t = ((C - O) . n) / (D . n)
    float denominador = ray.direction.dot(normal);
    if (std::fabs(denominador) < 1e-6f) {
        return false;  // raio paralelo ao disco
    }
    float t = (center - ray.origin).dot(normal) / denominador;
    if (t <= tMin || t >= tMax) {
        return false;
    }

    // Depois, o ponto precisa estar a no máximo "radius" do centro.
    // Comparamos os quadrados para não precisar tirar raiz.
    Vector3 p = ray.at(t);
    Vector3 q = p - center;
    if (q.dot(q) > radius * radius) {
        return false;
    }

    hit.t = t;
    hit.point = p;
    hit.normal = normal;

    // Textura: o disco ocupa o quadrado [0, 1] x [0, 1], com o centro em (0.5, 0.5).
    Vector3 axisA;
    Vector3 axisB;
    perpendicularAxes(normal, axisA, axisB);
    hit.u = 0.5f + q.dot(axisA) / (2.0f * radius);
    hit.v = 0.5f + q.dot(axisB) / (2.0f * radius);
    return true;
}
