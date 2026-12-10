#include "materials/CheckerTexture.h"

#include <cmath>
#include <stdexcept>

CheckerTexture::CheckerTexture(const Color& color1, const Color& color2, int squares) {
    if (squares <= 0) {
        throw std::invalid_argument("CheckerTexture: o número de casas deve ser positivo");
    }
    color1_ = color1;
    color2_ = color2;
    squares_ = squares;
}

Color CheckerTexture::colorAt(float u, float v) const {
    // Em qual coluna e em qual linha do tabuleiro o ponto caiu.
    // Ex.: com 8 casas, u = 0.3 dá 0.3 * 8 = 2.4, coluna 2.
    // Usamos floor (arredonda para baixo) para funcionar também com valores negativos.
    int coluna = (int)std::floor(u * squares_);
    int linha = (int)std::floor(v * squares_);

    // Como no tabuleiro de xadrez: se coluna + linha for par, uma cor; se ímpar, a outra.
    // (o resto de um número negativo por 2 pode dar -1, por isso testamos == 0)
    if ((coluna + linha) % 2 == 0) {
        return color1_;
    }
    return color2_;
}
