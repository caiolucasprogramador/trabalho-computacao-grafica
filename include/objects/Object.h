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
};
