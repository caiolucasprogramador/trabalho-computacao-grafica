#pragma once

#include "camera/Camera.h"
#include "scene/Scene.h"

#include <string>
#include <vector>

// Imagem RGB, 3 bytes por pixel, linha por linha. O pixel (0, 0) é o canto
// superior esquerdo (a mesma convenção de Camera::generateRay).
struct Image {
    int width = 0;
    int height = 0;
    std::vector<unsigned char> pixels;

    // Grava no formato PPM (P6). Devolve false se não conseguir gravar.
    bool savePpm(const std::string& path) const;
};

// Ray casting da cena inteira: um raio primário por pixel, o objeto mais próximo,
// e a cor vem do Lighting::shade (Phong com sombra).
class Renderer {
public:
    // step = 1: um raio por pixel. step > 1: um raio por bloco de step x step pixels
    // (imagem mais grosseira, mas bem mais rápida; serve enquanto o observador se move).
    // Divide o trabalho entre as threads da máquina.
    // Lança std::invalid_argument se width, height ou step não forem positivos.
    static Image render(const Scene& scene, const Camera& camera, int width, int height,
                        int step = 1);
};
