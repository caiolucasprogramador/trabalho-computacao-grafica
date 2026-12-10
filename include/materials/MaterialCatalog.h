#pragma once

#include "core/Color.h"
#include "materials/Material.h"
#include "materials/Texture.h"

// Os quatro tipos de material do cenário. Eles se diferenciam pelo jeito de
// refletir a luz (ks e shininess), não só pela cor:
//
//   fosco    - reboco, tijolo, terra: quase sem brilho
//   madeira  - barril, porta, janela: brilho fraco e espalhado
//   plástico - a bola: brilho branco forte e pequeno
//   metal    - aros do barril, maçaneta: cor escura e brilho muito concentrado
//
// Cada função recebe a cor do objeto e uma textura opcional (nullptr = sem
// textura). Com textura, passe a cor branca (1, 1, 1) para ver a textura
// como ela é, ou outra cor para tingi-la.
//
// Exemplo:
//   Material paredeCasa = matteMaterial(Color(1, 1, 1), &texturaTijolos);
//   Sphere bola(centro, 0.5f, &bolaMaterial);   // os objetos guardam o endereço

Material matteMaterial(const Color& color, const Texture* texture);
Material woodMaterial(const Color& color, const Texture* texture);
Material plasticMaterial(const Color& color, const Texture* texture);
Material metalMaterial(const Color& color, const Texture* texture);
