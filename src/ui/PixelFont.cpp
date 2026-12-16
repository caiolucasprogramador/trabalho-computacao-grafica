#include "ui/PixelFont.h"

// Desenho de cada caractere: 7 linhas de 5 colunas; '#' = ponto aceso.
struct Glyph {
    char symbol;
    const char* rows[7];
};

static const Glyph GLYPHS[] = {
    {'A', {".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"}},
    {'B', {"####.", "#...#", "#...#", "####.", "#...#", "#...#", "####."}},
    {'C', {".###.", "#...#", "#....", "#....", "#....", "#...#", ".###."}},
    {'D', {"####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####."}},
    {'E', {"#####", "#....", "#....", "####.", "#....", "#....", "#####"}},
    {'F', {"#####", "#....", "#....", "####.", "#....", "#....", "#...."}},
    {'G', {".###.", "#...#", "#....", "#.###", "#...#", "#...#", ".####"}},
    {'H', {"#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"}},
    {'I', {".###.", "..#..", "..#..", "..#..", "..#..", "..#..", ".###."}},
    {'J', {"..###", "...#.", "...#.", "...#.", "...#.", "#..#.", ".##.."}},
    {'K', {"#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#"}},
    {'L', {"#....", "#....", "#....", "#....", "#....", "#....", "#####"}},
    {'M', {"#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"}},
    {'N', {"#...#", "#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#"}},
    {'O', {".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."}},
    {'P', {"####.", "#...#", "#...#", "####.", "#....", "#....", "#...."}},
    {'Q', {".###.", "#...#", "#...#", "#...#", "#.#.#", "#..#.", ".##.#"}},
    {'R', {"####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"}},
    {'S', {".####", "#....", "#....", ".###.", "....#", "....#", "####."}},
    {'T', {"#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."}},
    {'U', {"#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."}},
    {'V', {"#...#", "#...#", "#...#", "#...#", "#...#", ".#.#.", "..#.."}},
    {'W', {"#...#", "#...#", "#...#", "#.#.#", "#.#.#", "#.#.#", ".#.#."}},
    {'X', {"#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#"}},
    {'Y', {"#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.."}},
    {'Z', {"#####", "....#", "...#.", "..#..", ".#...", "#....", "#####"}},
    {'0', {".###.", "#...#", "#..##", "#.#.#", "##..#", "#...#", ".###."}},
    {'1', {"..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."}},
    {'2', {".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####"}},
    {'3', {"#####", "...#.", "..#..", "...#.", "....#", "#...#", ".###."}},
    {'4', {"...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#."}},
    {'5', {"#####", "#....", "####.", "....#", "....#", "#...#", ".###."}},
    {'6', {"..##.", ".#...", "#....", "####.", "#...#", "#...#", ".###."}},
    {'7', {"#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..."}},
    {'8', {".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###."}},
    {'9', {".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.."}},
    {' ', {".....", ".....", ".....", ".....", ".....", ".....", "....."}},
    {'.', {".....", ".....", ".....", ".....", ".....", ".##..", ".##.."}},
    {',', {".....", ".....", ".....", ".....", ".##..", "..#..", ".#..."}},
    {':', {".....", ".##..", ".##..", ".....", ".##..", ".##..", "....."}},
    {'(', {"...#.", "..#..", ".#...", ".#...", ".#...", "..#..", "...#."}},
    {')', {".#...", "..#..", "...#.", "...#.", "...#.", "..#..", ".#..."}},
    {'-', {".....", ".....", ".....", ".###.", ".....", ".....", "....."}},
    {'+', {".....", "..#..", "..#..", "#####", "..#..", "..#..", "....."}},
    {'/', {"....#", "....#", "...#.", "..#..", ".#...", "#....", "#...."}},
    {'=', {".....", ".....", "#####", ".....", "#####", ".....", "....."}},
    {'!', {"..#..", "..#..", "..#..", "..#..", "..#..", ".....", "..#.."}},
    {'?', {".###.", "#...#", "....#", "...#.", "..#..", ".....", "..#.."}},
    {'%', {"##..#", "##..#", "...#.", "..#..", ".#...", "#..##", "#..##"}},
    {'>', {".#...", "..#..", "...#.", "....#", "...#.", "..#..", ".#..."}},
    {'\'', {"..#..", "..#..", ".#...", ".....", ".....", ".....", "....."}},
    {'*', {".....", "#.#.#", ".###.", "#####", ".###.", "#.#.#", "....."}},
    {'_', {".....", ".....", ".....", ".....", ".....", ".....", "#####"}},
    {'|', {"..#..", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."}},
    {'^', {"..#..", ".#.#.", "#...#", ".....", ".....", ".....", "....."}},
    {'[', {".###.", ".#...", ".#...", ".#...", ".#...", ".#...", ".###."}},
    {']', {".###.", "...#.", "...#.", "...#.", "...#.", "...#.", ".###."}},
    {'<', {"...#.", "..#..", ".#...", "#....", ".#...", "..#..", "...#."}},
};

static const int GLYPH_COUNT = sizeof(GLYPHS) / sizeof(GLYPHS[0]);

// Procura o desenho de c na tabela; nullptr se não houver.
static const Glyph* findGlyph(char c) {
    for (int i = 0; i < GLYPH_COUNT; i++) {
        if (GLYPHS[i].symbol == c) {
            return &GLYPHS[i];
        }
    }
    return nullptr;
}

void fillRectangle(Image& image, int x0, int y0, int x1, int y1, const unsigned char color[3]) {
    // Recorta o retângulo para dentro da imagem.
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > image.width) x1 = image.width;
    if (y1 > image.height) y1 = image.height;

    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            // Pixel (x, y): linha y, coluna x, 3 bytes (r, g, b) por pixel.
            int i = (y * image.width + x) * 3;
            image.pixels[i] = color[0];
            image.pixels[i + 1] = color[1];
            image.pixels[i + 2] = color[2];
        }
    }
}

bool PixelFont::hasGlyph(char c) {
    return findGlyph(c) != nullptr;
}

void PixelFont::drawText(Image& image, int x, int y, const std::string& text,
                         const unsigned char color[3], int scale) {
    int cursor = x;
    for (int k = 0; k < (int)text.size(); k++) {
        const Glyph* glyph = findGlyph(text[k]);
        if (glyph == nullptr) {
            glyph = findGlyph('?');
        }
        for (int row = 0; row < GLYPH_HEIGHT; row++) {
            for (int col = 0; col < GLYPH_WIDTH; col++) {
                if (glyph->rows[row][col] == '#') {
                    int px = cursor + col * scale;
                    int py = y + row * scale;
                    fillRectangle(image, px, py, px + scale, py + scale, color);
                }
            }
        }
        // Avança uma letra e mais uma coluna vazia de espaço.
        cursor += (GLYPH_WIDTH + 1) * scale;
    }
}

int PixelFont::textWidth(const std::string& text, int scale) {
    if (text.empty()) {
        return 0;
    }
    // Cada letra ocupa 6 colunas, menos o espaço depois da última.
    return ((int)text.size() * (GLYPH_WIDTH + 1) - 1) * scale;
}

std::string PixelFont::toPanelText(const std::string& text) {
    std::string result;
    int k = 0;
    while (k < (int)text.size()) {
        unsigned char c = (unsigned char)text[k];

        if (c < 128) {
            // ASCII: só passa para maiúscula.
            if (c >= 'a' && c <= 'z') {
                c = (unsigned char)(c - 'a' + 'A');
            }
            result += (char)c;
            k++;
        } else if (c == 0xC3 && k + 1 < (int)text.size()) {
            // Em UTF-8, as letras acentuadas do português são 2 bytes: 0xC3 e um
            // segundo byte que diz qual letra é. Maiúsculas: 0x80 a 0x9F;
            // minúsculas: as mesmas + 0x20.
            unsigned char d = (unsigned char)text[k + 1];
            if (d >= 0xA0) {
                d = (unsigned char)(d - 0x20);  // minúscula -> maiúscula
            }
            char letra = '?';
            if (d >= 0x80 && d <= 0x85) letra = 'A';  // À Á Â Ã Ä Å
            if (d == 0x87) letra = 'C';               // Ç
            if (d >= 0x88 && d <= 0x8B) letra = 'E';  // È É Ê Ë
            if (d >= 0x8C && d <= 0x8F) letra = 'I';  // Ì Í Î Ï
            if (d == 0x91) letra = 'N';               // Ñ
            if (d >= 0x92 && d <= 0x96) letra = 'O';  // Ò Ó Ô Õ Ö
            if (d >= 0x99 && d <= 0x9C) letra = 'U';  // Ù Ú Û Ü
            result += letra;
            k += 2;
        } else {
            // Outro caractere de vários bytes: pula os bytes de continuação
            // (os que começam com os bits 10) e põe um '?'.
            result += '?';
            k++;
            while (k < (int)text.size() && ((unsigned char)text[k] & 0xC0) == 0x80) {
                k++;
            }
        }
    }
    return result;
}

std::vector<std::string> PixelFont::wrap(const std::string& text, int maxChars) {
    std::vector<std::string> lines;
    std::string line;
    std::string word;

    // Percorre o texto juntando palavras; o espaço extra no fim fecha a última.
    std::string all = text + " ";
    for (int k = 0; k < (int)all.size(); k++) {
        if (all[k] != ' ') {
            word += all[k];
            continue;
        }
        if (word.empty()) {
            continue;
        }
        // A palavra cabe na linha atual? (+1 do espaço entre as palavras)
        if (line.empty()) {
            line = word;
        } else if ((int)(line.size() + 1 + word.size()) <= maxChars) {
            line += " " + word;
        } else {
            lines.push_back(line);
            line = word;
        }
        // Palavra maior que a linha inteira: corta em pedaços.
        while ((int)line.size() > maxChars) {
            lines.push_back(line.substr(0, maxChars));
            line = line.substr(maxChars);
        }
        word.clear();
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
    return lines;
}
