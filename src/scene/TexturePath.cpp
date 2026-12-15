#include "scene/TexturePath.h"

#include <fstream>

std::string texturePath(const std::string& fileName) {
    std::string pastas[3] = {"assets/textures/", "../assets/textures/",
                             "../../assets/textures/"};

    for (int i = 0; i < 3; i++) {
        std::string caminho = pastas[i] + fileName;
        // Se o arquivo abre, ele existe nessa pasta.
        std::ifstream teste(caminho, std::ios::binary);
        if (teste.good()) {
            return caminho;
        }
    }
    return pastas[0] + fileName;
}
