#include "materials/RepeatedTexture.h"

#include <cmath>
#include <stdexcept>

RepeatedTexture::RepeatedTexture(const Texture* texture, float repeatU, float repeatV,
                                 bool swapUV) {
    if (texture == nullptr) {
        throw std::invalid_argument("RepeatedTexture: a textura não pode ser nullptr");
    }
    if (repeatU <= 0.0f || repeatV <= 0.0f) {
        throw std::invalid_argument("RepeatedTexture: as repetições devem ser positivas");
    }
    texture_ = texture;
    repeatU_ = repeatU;
    repeatV_ = repeatV;
    swapUV_ = swapUV;
}

Color RepeatedTexture::colorAt(float u, float v) const {
    // 1) Troca u com v, se pedido (gira a imagem 90 graus).
    if (swapUV_) {
        float troca = u;
        u = v;
        v = troca;
    }

    // 2) Multiplicar u por 3 faz u ir de 0 a 3: a imagem cabe três vezes.
    u = u * repeatU_;
    v = v * repeatV_;

    // 3) Fica só a parte depois da vírgula, para voltar a [0, 1):
    //    2,25 -> 0,25 (é o mesmo ponto da terceira cópia da imagem).
    u = u - std::floor(u);
    v = v - std::floor(v);

    return texture_->colorAt(u, v);
}
