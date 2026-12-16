#include "ui/ControlPanel.h"

#include <algorithm>
#include <cstdint>

namespace {

struct Glyph {
    char symbol;
    std::uint8_t rows[5];  // 3 bits por linha (bit 2 = coluna da esquerda)
};

const Glyph kGlyphs[] = {
    {'A', {0b010, 0b101, 0b111, 0b101, 0b101}}, {'B', {0b110, 0b101, 0b110, 0b101, 0b110}},
    {'C', {0b111, 0b100, 0b100, 0b100, 0b111}}, {'E', {0b111, 0b100, 0b111, 0b100, 0b111}},
    {'I', {0b111, 0b010, 0b010, 0b010, 0b111}}, {'L', {0b100, 0b100, 0b100, 0b100, 0b111}},
    {'N', {0b101, 0b111, 0b111, 0b101, 0b101}}, {'O', {0b111, 0b101, 0b101, 0b101, 0b111}},
    {'P', {0b111, 0b101, 0b111, 0b100, 0b100}}, {'R', {0b110, 0b101, 0b110, 0b101, 0b101}},
    {'S', {0b111, 0b100, 0b111, 0b001, 0b111}}, {'T', {0b111, 0b010, 0b010, 0b010, 0b010}},
    {'V', {0b101, 0b101, 0b101, 0b101, 0b010}}, {'1', {0b010, 0b110, 0b010, 0b010, 0b111}},
    {'2', {0b111, 0b001, 0b111, 0b100, 0b111}}, {'3', {0b111, 0b001, 0b111, 0b001, 0b111}},
    {'+', {0b000, 0b010, 0b111, 0b010, 0b000}}, {'-', {0b000, 0b000, 0b111, 0b000, 0b000}},
};

constexpr int kScale = 2;      // cada ponto da fonte vira 2 x 2 pixels
constexpr int kGlyphAdvance = (3 + 1) * kScale;

// Os botões, na ordem da faixa. A ordem dos modos é a mesma das teclas 1 a 8.
struct Button {
    const char* label;
    PanelClick click;
};

const Button kButtons[ControlPanel::kButtonCount] = {
    {"PERS", {PanelClick::Kind::SetMode, ViewMode::Perspective}},
    {"ORTO", {PanelClick::Kind::SetMode, ViewMode::Orthographic}},
    {"CAVA", {PanelClick::Kind::SetMode, ViewMode::Cavalier}},
    {"CABI", {PanelClick::Kind::SetMode, ViewMode::Cabinet}},
    {"1 PT", {PanelClick::Kind::SetMode, ViewMode::OnePoint}},
    {"2 PT", {PanelClick::Kind::SetMode, ViewMode::TwoPoint}},
    {"3 PT", {PanelClick::Kind::SetMode, ViewMode::ThreePoint}},
    {"PLAN", {PanelClick::Kind::SetMode, ViewMode::TopDown}},
    {"+", {PanelClick::Kind::ZoomIn, ViewMode::Perspective}},
    {"-", {PanelClick::Kind::ZoomOut, ViewMode::Perspective}},
    {"RESET", {PanelClick::Kind::ResetScene, ViewMode::Perspective}},
};

const char* const kTooltips[ControlPanel::kButtonCount] = {
    "PERSPECTIVA (TECLA 1): VISTA NORMAL COM PROFUNDIDADE",
    "ORTOGRAFICA (TECLA 2): RAIOS PARALELOS, SEM PERSPECTIVA",
    "OBLIQUA CAVALEIRA (TECLA 3): PROFUNDIDADE SEM ENCURTAR",
    "OBLIQUA CABINET (TECLA 4): PROFUNDIDADE PELA METADE",
    "1 PONTO DE FUGA (TECLA 5): VISTA DE FRENTE",
    "2 PONTOS DE FUGA (TECLA 6): VISTA DE QUINA",
    "3 PONTOS DE FUGA (TECLA 7): VISTA DE CIMA, EM ANGULO",
    "PLANTA (TECLA 8): VISTA DE CIMA",
    "ZOOM: APROXIMA (TECLA +, OU RODA DO MOUSE)",
    "ZOOM: AFASTA (TECLA -, OU RODA DO MOUSE)",
    "RESETAR A CENA (TECLA R): TUDO VOLTA AO LUGAR E A COR ORIGINAL",
};

void fillRect(Image& image, int x0, int y0, int x1, int y1, const unsigned char color[3]) {
    for (int y = std::max(y0, 0); y < std::min(y1, image.height); ++y) {
        for (int x = std::max(x0, 0); x < std::min(x1, image.width); ++x) {
            std::copy(color, color + 3, &image.pixels[(static_cast<std::size_t>(y) * image.width + x) * 3]);
        }
    }
}

void drawGlyph(Image& image, char symbol, int x, int y, const unsigned char color[3]) {
    for (const Glyph& glyph : kGlyphs) {
        if (glyph.symbol != symbol) {
            continue;
        }
        for (int row = 0; row < 5; ++row) {
            for (int col = 0; col < 3; ++col) {
                if ((glyph.rows[row] >> (2 - col)) & 1) {
                    fillRect(image, x + col * kScale, y + row * kScale,
                             x + (col + 1) * kScale, y + (row + 1) * kScale, color);
                }
            }
        }
        return;
    }
}

// Largura de cada botão: a imagem inteira dividida igualmente.
int buttonLeft(int index, int imageWidth) {
    return index * imageWidth / ControlPanel::kButtonCount;
}

}  // namespace

PanelClick ControlPanel::buttonClick(int index) {
    return kButtons[index].click;
}

const char* ControlPanel::label(int index) {
    return kButtons[index].label;
}

const char* ControlPanel::tooltip(int index) {
    return kTooltips[index];
}

int ControlPanel::buttonAt(int px, int py, int imageWidth) {
    if (py < 0 || py >= kHeight || px < 0 || px >= imageWidth) {
        return -1;
    }
    for (int i = 0; i < kButtonCount; ++i) {
        if (px >= buttonLeft(i, imageWidth) && px < buttonLeft(i + 1, imageWidth)) {
            return i;
        }
    }
    return -1;
}

void ControlPanel::draw(Image& image, ViewMode activeMode, int hoverIndex) {
    static const unsigned char kBar[3] = {20, 22, 30};
    static const unsigned char kButton[3] = {52, 58, 78};
    static const unsigned char kActive[3] = {200, 140, 40};
    static const unsigned char kHover[3] = {88, 98, 130};
    static const unsigned char kActiveHover[3] = {225, 165, 65};
    static const unsigned char kText[3] = {240, 240, 245};

    fillRect(image, 0, 0, image.width, kHeight, kBar);
    for (int i = 0; i < kButtonCount; ++i) {
        const int left = buttonLeft(i, image.width);
        const int right = buttonLeft(i + 1, image.width);
        const bool active = kButtons[i].click.kind == PanelClick::Kind::SetMode &&
                            kButtons[i].click.mode == activeMode;
        fillRect(image, left + 2, 2, right - 2, kHeight - 2, active ? (i == hoverIndex ? kActiveHover : kActive)
                                           : (i == hoverIndex ? kHover : kButton));

        int length = 0;
        while (kButtons[i].label[length] != '\0') {
            ++length;
        }
        const int textWidth = length * kGlyphAdvance - kScale;
        const int textX = left + (right - left - textWidth) / 2;
        const int textY = (kHeight - 5 * kScale) / 2;
        for (int c = 0; c < length; ++c) {
            drawGlyph(image, kButtons[i].label[c], textX + c * kGlyphAdvance, textY, kText);
        }
    }
}

bool ControlPanel::hit(int px, int py, int imageWidth, PanelClick& click) {
    if (py < 0 || py >= kHeight || px < 0 || px >= imageWidth) {
        return false;
    }
    for (int i = 0; i < kButtonCount; ++i) {
        if (px >= buttonLeft(i, imageWidth) && px < buttonLeft(i + 1, imageWidth)) {
            click = kButtons[i].click;
            return true;
        }
    }
    return false;
}
