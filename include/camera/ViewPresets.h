#pragma once

#include "camera/Camera.h"
#include "core/Vector3.h"

// Vistas em perspectiva com 1, 2 e 3 pontos de fuga (item 3.1.2).
//
// O número de pontos de fuga não vem de uma projeção nova: vem de como a câmera
// está virada em relação aos eixos do mundo. Um eixo só tem ponto de fuga se
// as retas paralelas a ele não forem paralelas ao plano da imagem.
//
//   1 ponto:  a câmera olha ao longo de um eixo (z). Só as retas em z convergem.
//   2 pontos: a câmera olha na diagonal, na altura do alvo. As retas em x e em z
//             convergem; as verticais continuam paralelas.
//   3 pontos: a câmera olha na diagonal e de cima. As retas em x, y e z convergem.
//
// target é o ponto para onde a câmera olha; distance é a distância até ele.
// Lançam std::invalid_argument se distance não for positiva.
// A janela devolvida é quadrada, com a distância focal 2 (campo de visão de cerca de 53 graus).
namespace ViewPresets {

Camera onePoint(const Vector3& target, float distance);
Camera twoPoint(const Vector3& target, float distance);
Camera threePoint(const Vector3& target, float distance);

}  // namespace ViewPresets
