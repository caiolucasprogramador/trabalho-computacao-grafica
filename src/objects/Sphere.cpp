#include "objects/Sphere.h"

#include <cmath>
#include <stdexcept>

const float PI = 3.14159265f;

Sphere::Sphere(const Vector3& center, float radius, const Material* material) {
    if (radius <= 0.0f) {
        throw std::invalid_argument("Sphere: o raio deve ser positivo");
    }
    center_ = center;
    radius_ = radius;
    material_ = material;
}

bool Sphere::intersect(const Ray& ray, float tMin, float tMax, HitRecord& hit) const {
    // Um ponto do raio é P(t) = O + t*D.
    // Um ponto está na esfera quando |P - C|^2 = r^2.
    // Juntando as duas, chegamos em a*t^2 + b*t + c = 0, com:
    Vector3 oc = ray.origin - center_;  // vetor do centro até a origem do raio
    float a = ray.direction.dot(ray.direction);
    float b = 2.0f * oc.dot(ray.direction);
    float c = oc.dot(oc) - radius_ * radius_;

    // Bhaskara
    float delta = b * b - 4.0f * a * c;
    if (delta < 0.0f) {
        return false;  // o raio não encosta na esfera
    }

    float t1 = (-b - std::sqrt(delta)) / (2.0f * a);  // ponto de entrada (o mais próximo)
    float t2 = (-b + std::sqrt(delta)) / (2.0f * a);  // ponto de saída

    // Escolhe o t mais próximo que esteja dentro do intervalo (tMin, tMax).
    float t;
    if (t1 > tMin && t1 < tMax) {
        t = t1;
    } else if (t2 > tMin && t2 < tMax) {
        t = t2;  // acontece quando a origem do raio está dentro da esfera
    } else {
        return false;
    }

    hit.t = t;
    hit.point = ray.at(t);
    // Na esfera, a normal é o vetor do centro até o ponto, dividido pelo raio.
    hit.normal = (hit.point - center_) * (1.0f / radius_);

    // Coordenadas de textura (u, v), parecido com longitude e latitude.
    float longitude = std::atan2(hit.normal.z, hit.normal.x);  // entre -PI e PI
    float y = hit.normal.y;
    if (y > 1.0f) y = 1.0f;    // evita erro de arredondamento no asin
    if (y < -1.0f) y = -1.0f;
    float latitude = std::asin(y);                              // entre -PI/2 e PI/2
    hit.u = 0.5f + longitude / (2.0f * PI);  // vai de 0 a 1 dando a volta
    hit.v = 0.5f + latitude / PI;            // 0 no polo de baixo, 1 no de cima

    hit.material = material_;
    hit.object = this;
    return true;
}

bool Sphere::bounds(Vector3& minimo, Vector3& maximo) const {
    minimo = center_ - Vector3(radius_, radius_, radius_);
    maximo = center_ + Vector3(radius_, radius_, radius_);
    return true;
}
