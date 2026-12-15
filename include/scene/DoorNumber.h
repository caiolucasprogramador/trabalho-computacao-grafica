#pragma once

#include "core/Vector3.h"
#include "objects/Mesh.h"

#include <string>

// Escreve um número de porta (só algarismos, ex.: "23") numa malha, como num
// mostrador de 7 segmentos: cada algarismo é feito de até 7 retângulos.
//
//       a
//     f   b        Ex.: o 7 usa os segmentos a, b e c;
//       g               o 2 usa a, b, g, e e d.
//     e   c
//       d
//
// center: o centro do número, já um pouco à frente da porta (para não ficar
//         dentro dela).
// right:  a direção "para a direita" de quem olha a porta de frente (unitária,
//         horizontal). O "para cima" é sempre o y do mundo. A face fica virada
//         para right x up, que deve ser o lado de fora da porta.
// height: a altura de cada algarismo.
//
// Dá erro (std::invalid_argument) se o texto tiver algo que não seja algarismo.
void addDoorNumber(Mesh& mesh, const std::string& number, const Vector3& center,
                   const Vector3& right, float height);
