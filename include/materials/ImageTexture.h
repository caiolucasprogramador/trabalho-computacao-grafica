#pragma once

#include "core/Color.h"
#include "materials/Texture.h"

#include <string>
#include <vector>

// Textura lida de um arquivo de imagem no formato PPM.
// Aceita as duas versões do formato: P3 (números em texto) e P6 (bytes).
// Para usar um PNG ou JPG, converta antes para PPM (GIMP, Python/PIL etc.).
class ImageTexture : public Texture {
public:
    // Dá erro (std::runtime_error) se o arquivo não abrir ou não for um PPM válido.
    // Dica: use caminhos relativos sem acento, como "assets/textures/tijolo.ppm",
    // porque no Windows caminhos com acento podem não abrir.
    ImageTexture(const std::string& filename);

    // Cor do pixel mais próximo de (u, v). Valores fora de [0, 1] repetem a imagem.
    Color colorAt(float u, float v) const override;

    int width() const { return width_; }
    int height() const { return height_; }
    const std::string& filename() const { return filename_; }

    // Cor do pixel na coluna x e na linha y (linha 0 = topo da imagem).
    Color pixel(int x, int y) const { return pixels_[y * width_ + x]; }

private:
    std::string filename_;
    int width_;
    int height_;
    // Todos os pixels, uma linha depois da outra, de cima para baixo.
    std::vector<Color> pixels_;
};
