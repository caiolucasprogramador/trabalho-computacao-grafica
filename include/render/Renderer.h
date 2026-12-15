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

// Ray casting da cena inteira: raios primários pelos pixels, o objeto mais próximo,
// e a cor vem do Lighting::shade (Phong com sombra).
class Renderer {
public:
    // step = 1: imagem final, com antisserrilhado: 4 raios por pixel (uma grade 2 x 2
    // dentro do pixel) e a cor do pixel é a média deles. Suaviza as bordas e o
    // "chuvisco" das texturas vistas de longe.
    // step > 1: um raio por bloco de step x step pixels
    // (imagem mais grosseira, mas bem mais rápida; serve enquanto o observador se move).
    // Divide o trabalho entre as threads da máquina.
    // hitObjects (opcional): se não for nullptr, recebe, para cada pixel (linha por
    // linha), o objeto visto nele (nullptr = céu). A interface usa isso para desenhar
    // o contorno do objeto selecionado.
    // Lança std::invalid_argument se width, height ou step não forem positivos.
    static Image render(const Scene& scene, const Camera& camera, int width, int height,
                        int step = 1, std::vector<const Object*>* hitObjects = nullptr);
};
