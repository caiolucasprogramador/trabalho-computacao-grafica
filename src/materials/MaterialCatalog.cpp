#include "materials/MaterialCatalog.h"

// Em todos os materiais usamos ka = kd: a parte ambiente tem a mesma cor do
// objeto, e quem controla a força dela é a intensidade da luz ambiente.

Material matteMaterial(const Color& color, const Texture* texture) {
    // Quase nada de especular e um expoente baixo:
    // não aparece ponto de brilho, só a cor espalhada.
    Color ks(0.05f, 0.05f, 0.05f);
    return Material(color, color, ks, 2.0f, texture);
}

Material woodMaterial(const Color& color, const Texture* texture) {
    // Um pouco de especular com expoente médio: um brilho fraco e largo,
    // como madeira envernizada já gasta.
    Color ks(0.25f, 0.25f, 0.25f);
    return Material(color, color, ks, 20.0f, texture);
}

Material plasticMaterial(const Color& color, const Texture* texture) {
    // Especular forte e BRANCO: no plástico o brilho tem a cor da luz,
    // não a cor do objeto. Expoente alto: o brilho é um ponto pequeno.
    Color ks(0.7f, 0.7f, 0.7f);
    return Material(color, color, ks, 80.0f, texture);
}

Material metalMaterial(const Color& color, const Texture* texture) {
    // O metal reflete pouca luz difusa (parece escuro) e muita especular.
    // Diferente do plástico, o brilho do metal tem a cor do próprio metal:
    // misturamos metade da cor com metade de branco.
    Color kd = color * 0.3f;
    Color ks = color * 0.5f + Color(0.5f, 0.5f, 0.5f);
    return Material(kd, kd, ks, 200.0f, texture);
}
