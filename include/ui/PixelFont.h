#pragma once

#include "render/Renderer.h"

#include <string>
#include <vector>

// Fonte de pixels 5 x 7 para escrever texto direto na imagem (sem biblioteca).
// Cada letra é uma grade de 5 colunas por 7 linhas; cada ponto aceso vira um
// quadradinho de scale x scale pixels.
//
// Só tem letras maiúsculas sem acento, dígitos e alguma pontuação. Use
// toPanelText para converter um texto qualquer (minúsculas e acentos viram
// maiúsculas sem acento: "Árvore" -> "ARVORE").
class PixelFont {
public:
    static const int GLYPH_WIDTH = 5;
    static const int GLYPH_HEIGHT = 7;

    // Escreve text com o canto de cima à esquerda em (x, y).
    // Pontos fora da imagem são ignorados. Caracteres sem desenho viram '?'.
    static void drawText(Image& image, int x, int y, const std::string& text,
                         const unsigned char color[3], int scale);

    // Largura em pixels de um texto (já convertido) com essa escala.
    static int textWidth(const std::string& text, int scale);

    // Maiúsculas sem acento (UTF-8: á, ã, ç, é, õ, ...).
    static std::string toPanelText(const std::string& text);

    // true se a fonte tem desenho para o caractere c.
    static bool hasGlyph(char c);

    // Quebra o texto em linhas de no máximo maxChars caracteres, cortando nos espaços.
    static std::vector<std::string> wrap(const std::string& text, int maxChars);
};

// Pinta o retângulo [x0, x1) x [y0, y1) da imagem (o que ficar fora é ignorado).
void fillRectangle(Image& image, int x0, int y0, int x1, int y1, const unsigned char color[3]);
