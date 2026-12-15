#include "scene/DoorNumber.h"

#include <stdexcept>

// Retângulo no plano do número: x vai para a direita (right) e y para cima,
// medidos a partir do ponto "origem" (canto de baixo à esquerda do algarismo).
static void segmento(Mesh& mesh, const Vector3& origem, const Vector3& right, float x0,
                     float y0, float x1, float y1) {
    Vector3 up(0.0f, 1.0f, 0.0f);
    Vector3 a = origem + right * x0 + up * y0;  // baixo-esquerda
    Vector3 b = origem + right * x1 + up * y0;  // baixo-direita
    Vector3 c = origem + right * x1 + up * y1;  // cima-direita
    Vector3 d = origem + right * x0 + up * y1;  // cima-esquerda
    mesh.addRectangle(a, b, c, d, 1.0f, 1.0f);
}

void addDoorNumber(Mesh& mesh, const std::string& number, const Vector3& center,
                   const Vector3& right, float height) {
    // Segmentos acesos em cada algarismo, de 0 a 9.
    const char* segmentos[10] = {"abcdef", "bc", "abdeg", "abcdg", "bcfg",
                                 "acdfg", "acdefg", "abc", "abcdefg", "abcdfg"};

    float h = height;
    float w = 0.55f * h;      // largura de um algarismo
    float t = 0.14f * h;      // grossura do traço
    float espaco = 0.25f * h; // espaço entre dois algarismos

    int n = (int)number.size();
    float larguraTotal = n * w + (n - 1) * espaco;

    // Canto de baixo à esquerda do primeiro algarismo: metade da largura para a
    // esquerda do centro e metade da altura para baixo.
    Vector3 up(0.0f, 1.0f, 0.0f);
    Vector3 inicio = center - right * (larguraTotal / 2.0f) - up * (h / 2.0f);

    for (int i = 0; i < n; i++) {
        char letra = number[i];
        if (letra < '0' || letra > '9') {
            throw std::invalid_argument("addDoorNumber: o número só pode ter algarismos");
        }
        std::string acesos = segmentos[letra - '0'];
        Vector3 origem = inicio + right * (i * (w + espaco));

        for (int k = 0; k < (int)acesos.size(); k++) {
            char s = acesos[k];
            if (s == 'a') segmento(mesh, origem, right, 0.0f, h - t, w, h);
            if (s == 'b') segmento(mesh, origem, right, w - t, h / 2.0f, w, h);
            if (s == 'c') segmento(mesh, origem, right, w - t, 0.0f, w, h / 2.0f);
            if (s == 'd') segmento(mesh, origem, right, 0.0f, 0.0f, w, t);
            if (s == 'e') segmento(mesh, origem, right, 0.0f, 0.0f, t, h / 2.0f);
            if (s == 'f') segmento(mesh, origem, right, 0.0f, h / 2.0f, t, h);
            if (s == 'g') segmento(mesh, origem, right, 0.0f, h / 2.0f - t / 2.0f, w, h / 2.0f + t / 2.0f);
        }
    }
}
