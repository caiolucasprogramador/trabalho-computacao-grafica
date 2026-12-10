#pragma once

// Cor RGB. Cada canal vai normalmente de 0 (nada) a 1 (máximo).
// Durante a iluminação um canal pode passar de 1 (por exemplo, somando
// duas luzes); quem desenha o pixel é que limita o valor a 1 no final.
struct Color {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;

    Color() = default;

    Color(float red, float green, float blue) {
        r = red;
        g = green;
        b = blue;
    }

    // Soma canal a canal: junta a luz de duas fontes.
    Color operator+(const Color& o) const { return Color(r + o.r, g + o.g, b + o.b); }

    // Multiplica os três canais por um número: deixa a cor mais clara ou mais escura.
    Color operator*(float s) const { return Color(r * s, g * s, b * s); }

    // Multiplica canal a canal: é assim que a cor da luz "filtra" a cor do objeto.
    // Ex.: luz branca (1, 1, 1) * objeto vermelho (1, 0, 0) = vermelho.
    Color operator*(const Color& o) const { return Color(r * o.r, g * o.g, b * o.b); }
};
