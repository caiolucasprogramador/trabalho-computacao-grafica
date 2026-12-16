#include "objects/Cone.h"

#include "objects/GeometryHelpers.h"

#include <cmath>
#include <stdexcept>

const float PI = 3.14159265f;

Cone::Cone(const Vector3& baseCenter, const Vector3& axis, float height,
           float radius, const Material* material) {
    if (axis.length() == 0.0f) {
        throw std::invalid_argument("Cone: o eixo não pode ser o vetor nulo");
    }
    if (height <= 0.0f) {
        throw std::invalid_argument("Cone: a altura deve ser positiva");
    }
    if (radius <= 0.0f) {
        throw std::invalid_argument("Cone: o raio deve ser positivo");
    }
    baseCenter_ = baseCenter;
    axis_ = axis.normalized();
    height_ = height;
    radius_ = radius;
    material_ = material;
    apex_ = baseCenter_ + axis_ * height_;
    perpendicularAxes(axis_, axisU_, axisV_);
}

bool Cone::intersect(const Ray& ray, float tMin, float tMax, HitRecord& hit) const {
    // Duas partes: a lateral e a tampa da base. Mesma ideia do cilindro:
    // se a lateral acertar, a tampa só conta se estiver mais perto.
    bool acertou = false;

    if (intersectSide(ray, tMin, tMax, hit)) {
        acertou = true;
        tMax = hit.t;
    }
    // Tampa da base: a normal aponta para fora, ou seja, contra o eixo.
    if (intersectDisk(ray, baseCenter_, -axis_, radius_, tMin, tMax, hit)) {
        acertou = true;
    }

    if (acertou) {
        hit.material = material_;
        hit.object = this;
    }
    return acertou;
}

bool Cone::intersectSide(const Ray& ray, float tMin, float tMax, HitRecord& hit) const {
    // Ideia: olhando da ponta V, todo ponto P da lateral faz o mesmo ângulo
    // "theta" com o eixo. Pela definição do produto escalar:
    //   ((P - V) . eixo)^2 = |P - V|^2 * cos^2(theta)
    // O triângulo formado pela altura h e pelo raio r dá
    //   cos^2(theta) = h^2 / (h^2 + r^2)
    //
    // Substituindo P = O + t*D, chegamos de novo em a*t^2 + b*t + c = 0.
    float cos2 = (height_ * height_) / (height_ * height_ + radius_ * radius_);

    Vector3 co = ray.origin - apex_;       // da ponta até a origem do raio
    float dDotEixo = ray.direction.dot(axis_);
    float coDotEixo = co.dot(axis_);

    float a = dDotEixo * dDotEixo - ray.direction.dot(ray.direction) * cos2;
    float b = 2.0f * (dDotEixo * coDotEixo - ray.direction.dot(co) * cos2);
    float c = coDotEixo * coDotEixo - co.dot(co) * cos2;

    float raizes[2];
    if (std::fabs(a) < 1e-8f) {
        // a = 0: o raio é paralelo a uma das retas da lateral do cone.
        // A equação vira do 1º grau, b*t + c = 0, com uma solução só.
        if (std::fabs(b) < 1e-8f) {
            return false;
        }
        raizes[0] = -c / b;
        raizes[1] = raizes[0];
    } else {
        float delta = b * b - 4.0f * a * c;
        if (delta < 0.0f) {
            return false;
        }
        raizes[0] = (-b - std::sqrt(delta)) / (2.0f * a);
        raizes[1] = (-b + std::sqrt(delta)) / (2.0f * a);
        // Aqui "a" pode ser negativo, e aí a ordem das raízes se inverte.
        // Trocamos para garantir que raizes[0] seja a mais próxima.
        if (raizes[0] > raizes[1]) {
            float troca = raizes[0];
            raizes[0] = raizes[1];
            raizes[1] = troca;
        }
    }

    for (int i = 0; i < 2; i++) {
        float t = raizes[i];
        if (t <= tMin || t >= tMax) {
            continue;
        }

        // A equação acima é de um cone duplo e infinito (dois cones de
        // ponta com ponta). Só vale o pedaço entre a base e a ponta.
        Vector3 p = ray.at(t);
        float altura = (p - baseCenter_).dot(axis_);
        if (altura < 0.0f || altura > height_) {
            continue;
        }

        hit.t = t;
        hit.point = p;

        // A normal aponta para fora do eixo (radial), mas inclinada para cima,
        // porque a lateral do cone é inclinada. Somar radial*h com eixo*r
        // dá exatamente essa inclinação (perpendicular à lateral).
        Vector3 radial = (p - baseCenter_) - axis_ * altura;
        if (radial.length() < 1e-6f) {
            hit.normal = axis_;  // bem na ponta: não existe "para fora"
        } else {
            hit.normal = (radial.normalized() * height_ + axis_ * radius_).normalized();
        }

        // Textura: u dá a volta no cone, v sobe da base (0) até a ponta (1).
        float angulo = std::atan2(radial.dot(axisV_), radial.dot(axisU_));
        hit.u = 0.5f + angulo / (2.0f * PI);
        hit.v = altura / height_;
        return true;
    }
    return false;
}

// Metade da largura da tampa (um disco de raio r, de eixo axis) em cada eixo do mundo:
// r * sqrt(1 - axis_i^2).
static Vector3 capExtent(const Vector3& axis, float radius) {
    auto part = [radius](float a) {
        const float s = 1.0f - a * a;
        return radius * std::sqrt(s > 0.0f ? s : 0.0f);
    };
    return Vector3(part(axis.x), part(axis.y), part(axis.z));
}

bool Cone::bounds(Vector3& minimo, Vector3& maximo) const {
    const Vector3 e = capExtent(axis_, radius_);
    minimo = Vector3(std::fmin(baseCenter_.x - e.x, apex_.x), std::fmin(baseCenter_.y - e.y, apex_.y),
                     std::fmin(baseCenter_.z - e.z, apex_.z));
    maximo = Vector3(std::fmax(baseCenter_.x + e.x, apex_.x), std::fmax(baseCenter_.y + e.y, apex_.y),
                     std::fmax(baseCenter_.z + e.z, apex_.z));
    return true;
}
