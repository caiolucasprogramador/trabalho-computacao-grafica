#pragma once

#include "core/HitRecord.h"
#include "core/Ray.h"
#include "core/Vector3.h"

// Funções auxiliares usadas por mais de um objeto.

// Recebe um vetor unitário n e calcula dois vetores unitários, axisA e axisB,
// perpendiculares entre si e a n. Servem como "eixos x e y" de uma superfície,
// por exemplo para calcular as coordenadas de textura.
void perpendicularAxes(const Vector3& n, Vector3& axisA, Vector3& axisB);

// Interseção do raio com um disco (um círculo cheio, como a tampa de um cilindro).
// normal deve ser unitária. Se acertar, preenche t, point, normal, u e v do hit;
// material e object ficam por conta de quem chamou. Se não acertar, não altera hit.
bool intersectDisk(const Ray& ray, const Vector3& center, const Vector3& normal,
                   float radius, float tMin, float tMax, HitRecord& hit);
