#pragma once

#include "core/Color.h"
#include "materials/Texture.h"

// Textura de xadrez, calculada por conta (não precisa de imagem).
// O quadrado [0, 1] x [0, 1] de (u, v) é dividido em squares x squares casas,
// alternando as duas cores.
class CheckerTexture : public Texture {
public:
    // Dá erro (std::invalid_argument) se squares não for positivo.
    CheckerTexture(const Color& color1, const Color& color2, int squares);

    Color colorAt(float u, float v) const override;

private:
    Color color1_;
    Color color2_;
    int squares_;
};
