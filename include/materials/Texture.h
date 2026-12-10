#pragma once

#include "core/Color.h"

// Interface de toda textura: recebe as coordenadas (u, v) do ponto atingido,
// que cada objeto calcula no intersect (HitRecord::u e HitRecord::v),
// e devolve a cor da superfície naquele ponto.
//
// Convenção usada por todos os nossos objetos:
//   u = 0 na esquerda e u = 1 na direita
//   v = 0 embaixo     e v = 1 em cima
class Texture {
public:
    virtual ~Texture() = default;
    virtual Color colorAt(float u, float v) const = 0;
};
