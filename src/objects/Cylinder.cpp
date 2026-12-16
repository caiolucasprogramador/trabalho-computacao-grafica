#include "objects/Cylinder.h"

#include "objects/GeometryHelpers.h"

#include <cmath>
#include <stdexcept>

const float PI = 3.14159265f;

Cylinder::Cylinder(const Vector3& baseCenter, const Vector3& axis, float height,
                   float radius, const Material* material) {
    if (axis.length() == 0.0f) {
        throw std::invalid_argument("Cylinder: o eixo não pode ser o vetor nulo");
    }
    if (height <= 0.0f) {
        throw std::invalid_argument("Cylinder: a altura deve ser positiva");
    }
    if (radius <= 0.0f) {
        throw std::invalid_argument("Cylinder: o raio deve ser positivo");
    }
    baseCenter_ = baseCenter;
    axis_ = axis.normalized();
    height_ = height;
    radius_ = radius;
    material_ = material;
    topCenter_ = baseCenter_ + axis_ * height_;
    perpendicularAxes(axis_, axisU_, axisV_);
}

bool Cylinder::intersect(const Ray& ray, float tMin, float tMax, HitRecord& hit) const {
    // O cilindro tem três partes: a lateral e as duas tampas.
    // Testamos as três. Sempre que uma acerta, diminuímos tMax para o t dela:
    // assim a próxima parte só conta se estiver mais perto ainda.
    bool acertou = false;

    if (intersectSide(ray, tMin, tMax, hit)) {
        acertou = true;
        tMax = hit.t;
    }
    // Tampa de baixo: a normal aponta para fora, ou seja, contra o eixo.
    if (intersectDisk(ray, baseCenter_, -axis_, radius_, tMin, tMax, hit)) {
        acertou = true;
        tMax = hit.t;
    }
    // Tampa de cima: a normal aponta na direção do eixo.
    if (intersectDisk(ray, topCenter_, axis_, radius_, tMin, tMax, hit)) {
        acertou = true;
    }

    if (acertou) {
        hit.material = material_;
        hit.object = this;
    }
    return acertou;
}

bool Cylinder::intersectSide(const Ray& ray, float tMin, float tMax, HitRecord& hit) const {
    // Ideia: um ponto P está na lateral quando a distância dele até o eixo é r.
    // Para medir essa distância, tiramos de um vetor a parte que está na
    // direção do eixo:  vetor - (vetor . eixo) * eixo.
    // Sobra só a parte perpendicular ao eixo, e o tamanho dela é a distância.
    //
    // Fazendo isso com a origem e a direção do raio, caímos de novo numa
    // equação do 2º grau a*t^2 + b*t + c = 0, igual à da esfera.
    Vector3 oc = ray.origin - baseCenter_;
    Vector3 dPerp = ray.direction - axis_ * ray.direction.dot(axis_);
    Vector3 ocPerp = oc - axis_ * oc.dot(axis_);

    float a = dPerp.dot(dPerp);
    if (a < 1e-12f) {
        return false;  // raio paralelo ao eixo: só pode acertar as tampas
    }
    float b = 2.0f * dPerp.dot(ocPerp);
    float c = ocPerp.dot(ocPerp) - radius_ * radius_;

    float delta = b * b - 4.0f * a * c;
    if (delta < 0.0f) {
        return false;
    }

    // As duas raízes, da mais próxima para a mais distante.
    float raizes[2];
    raizes[0] = (-b - std::sqrt(delta)) / (2.0f * a);
    raizes[1] = (-b + std::sqrt(delta)) / (2.0f * a);

    for (int i = 0; i < 2; i++) {
        float t = raizes[i];
        if (t <= tMin || t >= tMax) {
            continue;
        }

        // A equação acima é de um cilindro infinito. Só vale o pedaço
        // entre a base (altura 0) e o topo (altura = height_).
        Vector3 p = ray.at(t);
        float altura = (p - baseCenter_).dot(axis_);
        if (altura < 0.0f || altura > height_) {
            continue;
        }

        hit.t = t;
        hit.point = p;

        // A normal sai do eixo e vai até o ponto, na altura do ponto.
        Vector3 radial = (p - baseCenter_) - axis_ * altura;
        hit.normal = radial * (1.0f / radius_);

        // Textura: u dá a volta no cilindro, v sobe da base (0) até o topo (1).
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

bool Cylinder::bounds(Vector3& minimo, Vector3& maximo) const {
    const Vector3 e = capExtent(axis_, radius_);
    minimo = Vector3(std::fmin(baseCenter_.x, topCenter_.x) - e.x,
                     std::fmin(baseCenter_.y, topCenter_.y) - e.y,
                     std::fmin(baseCenter_.z, topCenter_.z) - e.z);
    maximo = Vector3(std::fmax(baseCenter_.x, topCenter_.x) + e.x,
                     std::fmax(baseCenter_.y, topCenter_.y) + e.y,
                     std::fmax(baseCenter_.z, topCenter_.z) + e.z);
    return true;
}
