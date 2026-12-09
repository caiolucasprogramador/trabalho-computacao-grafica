#include "objects/Plane.h"

#include <cmath>
#include <stdexcept>

Plane::Plane(const Vector3& point, const Vector3& normal, const Material* material) {
    if (normal.length() == 0.0f) {
        throw std::invalid_argument("Plane: a normal não pode ser o vetor nulo");
    }
    point_ = point;
    normal_ = normal.normalized();
    material_ = material;

    // Para a textura, precisamos de dois eixos perpendiculares que fiquem
    // "deitados" no plano. Pegamos um vetor auxiliar qualquer que não seja
    // paralelo à normal e usamos o produto vetorial duas vezes.
    Vector3 auxiliar(0.0f, 1.0f, 0.0f);
    if (std::fabs(normal_.y) > 0.9f) {
        auxiliar = Vector3(1.0f, 0.0f, 0.0f);  // a normal é quase o eixo y
    }
    axisU_ = auxiliar.cross(normal_).normalized();
    axisV_ = normal_.cross(axisU_);
}

bool Plane::intersect(const Ray& ray, float tMin, float tMax, HitRecord& hit) const {
    // Um ponto P está no plano quando (P - P0) . n = 0.
    // Substituindo P = O + t*D e isolando t:
    //   t = ((P0 - O) . n) / (D . n)
    float denominador = ray.direction.dot(normal_);

    // Se D . n = 0, o raio é paralelo ao plano e nunca o atravessa.
    // Usamos um número bem pequeno em vez de 0 por causa de arredondamentos.
    if (std::fabs(denominador) < 1e-6f) {
        return false;
    }

    float t = (point_ - ray.origin).dot(normal_) / denominador;
    if (t <= tMin || t >= tMax) {
        return false;  // o plano está atrás do raio ou longe demais
    }

    hit.t = t;
    hit.point = ray.at(t);

    // O plano tem dois lados. A normal devolvida aponta sempre para o lado
    // de onde o raio veio, para a iluminação funcionar dos dois lados.
    if (denominador < 0.0f) {
        hit.normal = normal_;
    } else {
        hit.normal = -normal_;
    }

    // Coordenadas de textura: a posição do ponto medida nos dois eixos do plano.
    // Ficamos só com a parte depois da vírgula, assim a textura se repete
    // a cada 1 unidade, como um piso de ladrilhos.
    Vector3 p = hit.point - point_;
    float x = p.dot(axisU_);
    float y = p.dot(axisV_);
    hit.u = x - std::floor(x);
    hit.v = y - std::floor(y);

    hit.material = material_;
    hit.object = this;
    return true;
}
