#pragma once

#include "core/Color.h"
#include "materials/Texture.h"

// "Embrulha" outra textura para mudar como ela cobre o objeto:
//   - repete a imagem repeatU vezes na direção u e repeatV vezes na direção v;
//   - se swapUV for true, troca u com v (gira a imagem 90 graus).
//
// Serve para objetos que calculam o (u, v) sozinhos, como o cilindro: nele u dá
// a volta e v sobe. No barril, as tábuas da imagem estão deitadas; trocando u
// com v, elas ficam em pé, como as aduelas de um barril de verdade.
// (Na malha não precisa: addRectangle e addBox já repetem pelo tamanho.)
class RepeatedTexture : public Texture {
public:
    // Não é dona da textura original: ela deve continuar existindo.
    // Dá erro (std::invalid_argument) se texture for nullptr ou se as
    // repetições não forem positivas.
    RepeatedTexture(const Texture* texture, float repeatU, float repeatV, bool swapUV);

    Color colorAt(float u, float v) const override;

private:
    const Texture* texture_;
    float repeatU_;
    float repeatV_;
    bool swapUV_;
};
