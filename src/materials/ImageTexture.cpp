#include "materials/ImageTexture.h"

#include <cmath>
#include <fstream>
#include <stdexcept>

// Formato PPM (o mais simples que existe para imagens coloridas):
//
//   P6            <- tipo: P6 = pixels em bytes, P3 = pixels em texto
//   # comentário  <- linhas com # são ignoradas
//   640 480       <- largura e altura
//   255           <- valor máximo de cada canal
//   ...pixels...  <- r g b do primeiro pixel, r g b do segundo...
//                    da esquerda para a direita, de cima para baixo
//
// Esta função lê o próximo número do cabeçalho, pulando espaços,
// quebras de linha e comentários.
// (static: a função só existe dentro deste arquivo .cpp)
static int lerNumeroDoCabecalho(std::ifstream& arquivo) {
    while (true) {
        int c = arquivo.peek();  // olha o próximo caractere sem tirá-lo do arquivo
        if (c == '#') {
            std::string comentario;
            std::getline(arquivo, comentario);  // descarta até o fim da linha
        } else if (c == ' ' || c == '\n' || c == '\r' || c == '\t') {
            arquivo.get();  // descarta o espaço
        } else {
            break;  // achou o começo do número (ou o fim do arquivo)
        }
    }

    int numero = 0;
    if (!(arquivo >> numero)) {
        throw std::runtime_error("ImageTexture: cabeçalho do PPM inválido");
    }
    return numero;
}

ImageTexture::ImageTexture(const std::string& filename) {
    filename_ = filename;
    // ios::binary: no Windows, sem isso alguns bytes do P6 seriam trocados.
    std::ifstream arquivo(filename, std::ios::binary);
    if (!arquivo) {
        throw std::runtime_error("ImageTexture: não foi possível abrir " + filename);
    }

    std::string tipo;
    arquivo >> tipo;
    if (tipo != "P3" && tipo != "P6") {
        throw std::runtime_error("ImageTexture: " + filename + " não é um PPM (P3 ou P6)");
    }

    width_ = lerNumeroDoCabecalho(arquivo);
    height_ = lerNumeroDoCabecalho(arquivo);
    int maximo = lerNumeroDoCabecalho(arquivo);
    if (width_ <= 0 || height_ <= 0) {
        throw std::runtime_error("ImageTexture: largura e altura devem ser positivas");
    }
    if (maximo <= 0 || maximo > 255) {
        throw std::runtime_error("ImageTexture: só aceitamos valor máximo entre 1 e 255");
    }

    // No P6, depois do valor máximo vem exatamente um espaço e logo os bytes.
    if (tipo == "P6") {
        arquivo.get();
    }

    int total = width_ * height_;
    for (int i = 0; i < total; i++) {
        int r = 0;
        int g = 0;
        int b = 0;
        if (tipo == "P6") {
            unsigned char rgb[3];
            arquivo.read((char*)rgb, 3);  // lê 3 bytes, cada um de 0 a 255
            r = rgb[0];
            g = rgb[1];
            b = rgb[2];
        } else {
            arquivo >> r >> g >> b;       // lê 3 números escritos em texto
        }
        if (!arquivo) {
            throw std::runtime_error("ImageTexture: " + filename + " terminou antes de todos os pixels");
        }

        // Dividindo pelo máximo, cada canal fica entre 0 e 1.
        float m = (float)maximo;
        pixels_.push_back(Color(r / m, g / m, b / m));
    }
}

Color ImageTexture::colorAt(float u, float v) const {
    // 1) Repetição: fora de [0, 1], ficamos só com a parte depois da vírgula.
    //    (u = 1 exatamente fica como está, que é a borda direita da imagem)
    if (u < 0.0f || u > 1.0f) {
        u = u - std::floor(u);
    }
    if (v < 0.0f || v > 1.0f) {
        v = v - std::floor(v);
    }

    // 2) De (u, v) para (coluna, linha) da imagem.
    //    u vai da esquerda (0) para a direita (1): coluna = u * largura.
    //    v vai de baixo (0) para cima (1), mas a linha 0 da imagem é a de CIMA,
    //    por isso usamos (1 - v).
    int x = (int)(u * width_);
    int y = (int)((1.0f - v) * height_);

    // u = 1 daria x = largura, uma coluna que não existe: fica na última.
    // (o mesmo para a linha)
    if (x >= width_) {
        x = width_ - 1;
    }
    if (y >= height_) {
        y = height_ - 1;
    }
    if (x < 0) {
        x = 0;
    }
    if (y < 0) {
        y = 0;
    }

    // 3) Os pixels estão guardados linha após linha: antes da linha y
    //    existem y linhas completas de width_ pixels cada.
    return pixels_[y * width_ + x];
}
