#pragma once

#include "core/Vector3.h"

class Material;
class Object;

// Informações sobre o ponto em que um raio atingiu um objeto.
struct HitRecord {
    float t = 0.0f;       // distância ao longo do raio: ponto = origem + t * direção
    Vector3 point;
    Vector3 normal;       // unitária e apontando para fora da superfície
    float u = 0.0f;       // coordenadas de textura, em [0, 1]
    float v = 0.0f;
    const Material* material = nullptr;  // não é dono: os materiais vivem na cena
    const Object* object = nullptr;      // objeto atingido, usado pelo pick
};
