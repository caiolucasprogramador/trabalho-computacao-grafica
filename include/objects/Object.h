#pragma once

#include "core/HitRecord.h"
#include "core/Ray.h"

class Object {
public:
    virtual ~Object() = default;

    // Devolve true se o raio atinge o objeto em algum t com tMin < t < tMax.
    // Nesse caso preenche hit com a interseção mais próxima dentro do intervalo;
    // caso contrário, não altera hit.
    virtual bool intersect(const Ray& ray, float tMin, float tMax,
                           HitRecord& hit) const = 0;

    // Caixa que envolve o objeto (menor e maior x, y e z). Devolve false se o
    // objeto não tem caixa (um plano infinito, por exemplo). Serve para achar o
    // centro de um objeto: é em torno dele que a interface gira e escala.
    virtual bool bounds(Vector3& /*minimo*/, Vector3& /*maximo*/) const { return false; }
};
