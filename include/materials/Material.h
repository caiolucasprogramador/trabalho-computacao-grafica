#pragma once

#include "core/Color.h"
#include "materials/Texture.h"

// Material no modelo de Phong: diz como a superfície reflete a luz.
//
//   ka (ambiente):  quanto da luz ambiente a superfície reflete
//   kd (difusa):    a "cor" do objeto, espalhada igual para todos os lados
//   ks (especular): o brilho refletido como num espelho (o ponto claro)
//   shininess (m):  o tamanho do brilho; quanto maior, menor e mais concentrado
//
// Cada coeficiente é uma cor, porque cada canal (r, g, b) reflete de um jeito.
//
// Textura (opcional): se houver, a cor da textura no ponto (u, v) é multiplicada
// por ka e kd. Com textura, use ka e kd brancos ou cinzas: eles passam a dizer
// só "quanto" da cor da textura é refletido.
class Material {
public:
    // Dá erro (std::invalid_argument) se algum canal for negativo ou se
    // shininess não for positivo. texture pode ser nullptr (sem textura).
    // O material não é dono da textura: ela deve continuar existindo
    // enquanto o material for usado.
    Material(const Color& ambient, const Color& diffuse, const Color& specular,
             float shininess, const Texture* texture);

    // ka e kd no ponto atingido, já com a textura (se houver).
    // u e v vêm do HitRecord.
    Color ambientAt(float u, float v) const;
    Color diffuseAt(float u, float v) const;

    const Color& ambient() const { return ambient_; }
    const Color& diffuse() const { return diffuse_; }
    const Color& specular() const { return specular_; }
    float shininess() const { return shininess_; }
    const Texture* texture() const { return texture_; }

private:
    Color ambient_;
    Color diffuse_;
    Color specular_;
    float shininess_;
    const Texture* texture_;
};
