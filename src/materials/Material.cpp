#include "materials/Material.h"

#include <stdexcept>

// Verdadeiro se algum canal da cor for negativo.
// (static: a função só existe dentro deste arquivo .cpp)
static bool temCanalNegativo(const Color& c) {
    return c.r < 0.0f || c.g < 0.0f || c.b < 0.0f;
}

Material::Material(const Color& ambient, const Color& diffuse, const Color& specular,
                   float shininess, const Texture* texture) {
    if (temCanalNegativo(ambient) || temCanalNegativo(diffuse) || temCanalNegativo(specular)) {
        throw std::invalid_argument("Material: os coeficientes não podem ser negativos");
    }
    if (shininess <= 0.0f) {
        throw std::invalid_argument("Material: o expoente de brilho deve ser positivo");
    }
    ambient_ = ambient;
    diffuse_ = diffuse;
    specular_ = specular;
    shininess_ = shininess;
    texture_ = texture;
}

Color Material::ambientAt(float u, float v) const {
    if (texture_ == nullptr) {
        return ambient_;
    }
    // Multiplicação canal a canal: ka "filtra" a cor da textura.
    return ambient_ * texture_->colorAt(u, v);
}

Color Material::diffuseAt(float u, float v) const {
    if (texture_ == nullptr) {
        return diffuse_;
    }
    return diffuse_ * texture_->colorAt(u, v);
}
