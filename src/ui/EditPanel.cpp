#include "ui/EditPanel.h"

#include "ui/PixelFont.h"

#include <iomanip>
#include <sstream>
#include <vector>

// ------------------------------------------------------------------ cores do painel
static const unsigned char FUNDO[3] = {28, 30, 38};
static const unsigned char TEXTO[3] = {235, 235, 240};
static const unsigned char DESTAQUE[3] = {240, 190, 60};
static const unsigned char CINZA[3] = {150, 155, 170};
static const unsigned char BOTAO[3] = {60, 66, 88};
static const unsigned char BOTAO_ATIVO[3] = {200, 140, 40};
static const unsigned char MOLDURA[3] = {255, 255, 255};

static const int MARGEM = 8;
static const int LINHA = 10;  // altura de uma linha de texto (7 da letra + 3 de espaço)
static const int MAX_CARACTERES = (EditPanel::WIDTH - 2 * MARGEM) / (PixelFont::GLYPH_WIDTH + 1);

// Altura (y) de cada parte do painel. Fixas, para os botões não "pularem".
static const int Y_TITULO = 8;
static const int Y_NOME = 22;  // até 3 linhas
static const int Y_INFO = 56;  // até 6 linhas
static const int Y_MODO = 116;
static const int Y_TITULO_MOVER = 146;
static const int Y_MOVER = 158;
static const int Y_PASSO = 186;
static const int Y_VOLTAR = 210;
static const int Y_TITULO_COR = 242;
static const int Y_BARRAS = 256;   // 3 barras (R, G, B), uma a cada 18 pixels
static const int Y_CORES = 322;    // atalhos da paleta
static const int Y_COR_ORIGINAL = 348;
static const int Y_DESMARCAR = 374;

// Barras de cor: começam em BARRA_X0, têm BARRA_LARGURA pixels e BARRA_ALTURA
// de altura. O valor 0 fica na primeira coluna e o 1 na última.
static const int BARRA_X0 = 24;
static const int BARRA_LARGURA = 170;
static const int BARRA_ALTURA = 12;
static const int BARRA_ESPACO = 18;
// Quadrado com a cor escolhida, à direita das barras.
static const int AMOSTRA_X0 = 226;
static const int AMOSTRA_X1 = EditPanel::WIDTH - MARGEM;

// ------------------------------------------------------------------ paleta
static const char* NOMES[EditPanel::COLOR_COUNT] = {
    "VERMELHO", "LARANJA", "AMARELO", "VERDE", "AZUL", "ROXO", "BRANCO", "PRETO"};

Color EditPanel::paletteColor(int i) {
    if (i == 0) return Color(0.85f, 0.12f, 0.10f);
    if (i == 1) return Color(0.95f, 0.50f, 0.10f);
    if (i == 2) return Color(0.95f, 0.85f, 0.15f);
    if (i == 3) return Color(0.20f, 0.70f, 0.25f);
    if (i == 4) return Color(0.15f, 0.35f, 0.90f);
    if (i == 5) return Color(0.55f, 0.25f, 0.75f);
    if (i == 6) return Color(0.95f, 0.95f, 0.95f);
    return Color(0.08f, 0.08f, 0.08f);
}

const char* EditPanel::paletteName(int i) {
    if (i < 0 || i >= COLOR_COUNT) {
        return "ORIGINAL";
    }
    return NOMES[i];
}

int EditPanel::paletteIndex(const Color& color) {
    for (int i = 0; i < COLOR_COUNT; i++) {
        Color c = paletteColor(i);
        if (c.r == color.r && c.g == color.g && c.b == color.b) {
            return i;
        }
    }
    return -1;
}

// ------------------------------------------------------------------ botões
// Um botão do painel: retângulo [x0, x1) x [y0, y1), o texto e o que ele pede.
struct PanelButton {
    int x0, y0, x1, y1;
    std::string label;
    EditClick click;
    bool active;      // desenhado em destaque
    int swatch;       // >= 0: é um quadradinho da paleta com essa cor
};

static PanelButton makeButton(int x0, int y0, int x1, int y1, const std::string& label,
                              const EditClick& click, bool active) {
    PanelButton b;
    b.x0 = x0;
    b.y0 = y0;
    b.x1 = x1;
    b.y1 = y1;
    b.label = label;
    b.click = click;
    b.active = active;
    b.swatch = -1;
    return b;
}

static EditClick moveClick(float x, float y, float z) {
    EditClick c;
    c.action = EditAction::Move;
    c.direction = Vector3(x, y, z);
    return c;
}

static EditClick simpleClick(EditAction action) {
    EditClick c;
    c.action = action;
    return c;
}

// A lista de botões. É usada tanto para desenhar quanto para saber onde o
// clique caiu, assim as duas coisas nunca ficam diferentes.
static std::vector<PanelButton> buttons(const EditPanelState& state) {
    std::vector<PanelButton> lista;
    if (!state.hasSelection) {
        return lista;
    }
    int largura = EditPanel::WIDTH - 2 * MARGEM;

    // Objeto inteiro ou só a peça clicada: dois botões, o escolhido em destaque.
    int metade = (largura - 6) / 2;
    std::string inteiro = "INTEIRO (" + std::to_string(state.groupSize) +
                          (state.groupSize == 1 ? " PEÇA)" : " PEÇAS)");
    lista.push_back(makeButton(MARGEM, Y_MODO, MARGEM + metade, Y_MODO + 18, inteiro,
                               simpleClick(EditAction::SelectWhole), state.wholeObject));
    lista.push_back(makeButton(MARGEM + metade + 6, Y_MODO, MARGEM + largura, Y_MODO + 18,
                               "SÓ ESTA PEÇA", simpleClick(EditAction::SelectPiece),
                               !state.wholeObject));

    // Mover: 6 botões lado a lado (X-, X+, Y-, Y+, Z-, Z+).
    const char* rotulos[6] = {"X-", "X+", "Y-", "Y+", "Z-", "Z+"};
    float direcoes[6][3] = {{-1, 0, 0}, {1, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}};
    int espaco = 4;
    int w = (largura - 5 * espaco) / 6;
    for (int i = 0; i < 6; i++) {
        int x0 = MARGEM + i * (w + espaco);
        lista.push_back(makeButton(x0, Y_MOVER, x0 + w, Y_MOVER + 22, rotulos[i],
                                   moveClick(direcoes[i][0], direcoes[i][1], direcoes[i][2]),
                                   false));
    }

    // Passo do movimento: 3 opções, a atual em destaque.
    float passos[3] = {0.1f, 0.5f, 1.0f};
    const char* textos[3] = {"0.1", "0.5", "1.0"};
    for (int i = 0; i < 3; i++) {
        int x0 = MARGEM + 54 + i * 64;
        EditClick c;
        c.action = EditAction::SetStep;
        c.step = passos[i];
        bool ativo = state.step > passos[i] - 0.01f && state.step < passos[i] + 0.01f;
        lista.push_back(makeButton(x0, Y_PASSO, x0 + 58, Y_PASSO + 18, textos[i], c, ativo));
    }

    lista.push_back(makeButton(MARGEM, Y_VOLTAR, MARGEM + largura, Y_VOLTAR + 20,
                               "VOLTAR AO LUGAR", simpleClick(EditAction::ResetPosition),
                               false));

    // Atalhos da paleta: 8 quadradinhos coloridos.
    int lado = 26;
    int espacoCor = (largura - EditPanel::COLOR_COUNT * lado) / (EditPanel::COLOR_COUNT - 1);
    for (int i = 0; i < EditPanel::COLOR_COUNT; i++) {
        int x0 = MARGEM + i * (lado + espacoCor);
        EditClick c;
        c.action = EditAction::SetColor;
        c.colorIndex = i;
        PanelButton b = makeButton(x0, Y_CORES, x0 + lado, Y_CORES + 18,
                                   EditPanel::paletteName(i), c,
                                   state.hasOwnColor && state.colorIndex == i);
        b.swatch = i;
        lista.push_back(b);
    }

    lista.push_back(makeButton(MARGEM, Y_COR_ORIGINAL, MARGEM + largura, Y_COR_ORIGINAL + 20,
                               "COR ORIGINAL", simpleClick(EditAction::ResetColor),
                               !state.hasOwnColor && !state.inheritsColor));
    lista.push_back(makeButton(MARGEM, Y_DESMARCAR, MARGEM + largura, Y_DESMARCAR + 20,
                               "DESMARCAR", simpleClick(EditAction::Deselect), false));
    return lista;
}

// ------------------------------------------------------------------ barras de cor

// Converte um canal de 0 a 1 para um byte de 0 a 255 (limitando nas pontas).
static unsigned char toByte(float x) {
    if (x < 0.0f) x = 0.0f;
    if (x > 1.0f) x = 1.0f;
    return (unsigned char)(x * 255.0f + 0.5f);
}

// Canal c de uma cor (0 = r, 1 = g, 2 = b).
static float channelOf(const Color& cor, int c) {
    if (c == 0) return cor.r;
    if (c == 1) return cor.g;
    return cor.b;
}

float EditPanel::sliderValue(int x) {
    // Regra de três: a primeira coluna da barra vale 0 e a última vale 1.
    float valor = (float)(x - BARRA_X0) / (float)(BARRA_LARGURA - 1);
    if (valor < 0.0f) valor = 0.0f;
    if (valor > 1.0f) valor = 1.0f;
    return valor;
}

void EditPanel::sliderPoint(int channel, float value, int& x, int& y) {
    x = BARRA_X0 + (int)(value * (BARRA_LARGURA - 1) + 0.5f);
    y = Y_BARRAS + channel * BARRA_ESPACO + BARRA_ALTURA / 2;
}

// Desenha as três barras. Cada barra é um degradê: a coluna x mostra a cor que
// o objeto teria se aquele canal valesse o valor da coluna (os outros dois
// canais ficam como estão). Um traço branco marca o valor atual.
static void drawSliders(Image& image, int left, const Color& cor) {
    const char* nomes[3] = {"R", "G", "B"};
    for (int c = 0; c < 3; c++) {
        int y0 = Y_BARRAS + c * BARRA_ESPACO;
        PixelFont::drawText(image, left + MARGEM, y0 + 2, nomes[c], TEXTO, 1);

        for (int i = 0; i < BARRA_LARGURA; i++) {
            float v = (float)i / (float)(BARRA_LARGURA - 1);
            Color coluna = cor;
            if (c == 0) coluna.r = v;
            if (c == 1) coluna.g = v;
            if (c == 2) coluna.b = v;
            unsigned char rgb[3] = {toByte(coluna.r), toByte(coluna.g), toByte(coluna.b)};
            int x = left + BARRA_X0 + i;
            fillRectangle(image, x, y0, x + 1, y0 + BARRA_ALTURA, rgb);
        }

        // Marcador do valor atual (com uma borda escura para aparecer em qualquer cor).
        int mx = left + BARRA_X0 + (int)(channelOf(cor, c) * (BARRA_LARGURA - 1) + 0.5f);
        fillRectangle(image, mx - 2, y0 - 2, mx + 3, y0 + BARRA_ALTURA + 2, FUNDO);
        fillRectangle(image, mx - 1, y0 - 2, mx + 2, y0 + BARRA_ALTURA + 2, MOLDURA);

        // O valor de 0 a 255, à direita da barra.
        std::string numero = std::to_string((int)toByte(channelOf(cor, c)));
        PixelFont::drawText(image, left + BARRA_X0 + BARRA_LARGURA + 6, y0 + 2, numero, TEXTO, 1);
    }

    // Amostra da cor escolhida, com moldura branca.
    int y0 = Y_BARRAS - 2;
    int y1 = Y_BARRAS + 2 * BARRA_ESPACO + BARRA_ALTURA + 2;
    fillRectangle(image, left + AMOSTRA_X0 - 1, y0 - 1, left + AMOSTRA_X1 + 1, y1 + 1, MOLDURA);
    unsigned char rgb[3] = {toByte(cor.r), toByte(cor.g), toByte(cor.b)};
    fillRectangle(image, left + AMOSTRA_X0, y0, left + AMOSTRA_X1, y1, rgb);
}

// ------------------------------------------------------------------ desenho

static std::string formatVector(const Vector3& v) {
    std::ostringstream texto;
    texto << std::fixed << std::setprecision(2) << "(" << v.x << ", " << v.y << ", " << v.z
          << ")";
    return texto.str();
}

static std::string formatNumber(float x) {
    std::ostringstream texto;
    texto << std::fixed << std::setprecision(2) << x;
    return texto.str();
}

// Escreve uma linha de texto (convertida para a fonte) no painel.
static void write(Image& image, int left, int y, const std::string& text,
                  const unsigned char color[3]) {
    PixelFont::drawText(image, left + MARGEM, y, PixelFont::toPanelText(text), color, 1);
}

static void drawHelp(Image& image, int left) {
    int y = image.height - MARGEM - 6 * LINHA;
    write(image, left, y, "TECLAS", DESTAQUE);
    write(image, left, y + LINHA, "SETAS E PGUP/PGDN: MOVEM O OBJETO", CINZA);
    write(image, left, y + 2 * LINHA, "W A S D: ANDA    Q / E: SOBE / DESCE", CINZA);
    write(image, left, y + 3 * LINHA, "1 A 8: PROJEÇÃO    + / -: ZOOM", CINZA);
    write(image, left, y + 4 * LINHA, "CLIQUE NA CENA: SELECIONA (PICK)", CINZA);
    write(image, left, y + 5 * LINHA, "ESC: FECHA", CINZA);
}

void EditPanel::draw(Image& image, int left, const EditPanelState& state) {
    fillRectangle(image, left, 0, left + WIDTH, image.height, FUNDO);
    // Linha separando a cena do painel.
    fillRectangle(image, left, 0, left + 2, image.height, BOTAO);

    if (!state.hasSelection) {
        write(image, left, Y_TITULO, "PICK", DESTAQUE);
        write(image, left, Y_NOME, "CLIQUE EM UM OBJETO DA CENA PARA", TEXTO);
        write(image, left, Y_NOME + LINHA, "VER AS INFORMAÇÕES DELE, MOVÊ-LO", TEXTO);
        write(image, left, Y_NOME + 2 * LINHA, "E MUDAR A COR DELE.", TEXTO);
        write(image, left, Y_NOME + 4 * LINHA, "O OBJETO ESCOLHIDO GANHA UM", CINZA);
        write(image, left, Y_NOME + 5 * LINHA, "CONTORNO AMARELO.", CINZA);
        drawHelp(image, left);
        return;
    }

    // ---- informações do pick
    write(image, left, Y_TITULO, "OBJETO SELECIONADO (PICK)", DESTAQUE);
    std::vector<std::string> linhas =
        PixelFont::wrap(PixelFont::toPanelText(state.name), MAX_CARACTERES);
    for (int i = 0; i < (int)linhas.size() && i < 3; i++) {
        write(image, left, Y_NOME + i * LINHA, linhas[i], TEXTO);
    }

    write(image, left, Y_INFO, "PONTO    " + formatVector(state.point), TEXTO);
    write(image, left, Y_INFO + LINHA, "NORMAL   " + formatVector(state.normal), TEXTO);
    write(image, left, Y_INFO + 2 * LINHA, "DISTÂNCIA (T)  " + formatNumber(state.distance),
          TEXTO);
    write(image, left, Y_INFO + 3 * LINHA, "DESLOC.  " + formatVector(state.offset), TEXTO);
    std::string cor = "COR      ";
    if (state.hasOwnColor) {
        cor += "RGB (" + std::to_string((int)toByte(state.color.r)) + ", " +
               std::to_string((int)toByte(state.color.g)) + ", " +
               std::to_string((int)toByte(state.color.b)) + ")";
    } else if (state.inheritsColor) {
        cor += "A DO ORIGINAL";
    } else {
        cor += "ORIGINAL (MATERIAL)";
    }
    write(image, left, Y_INFO + 4 * LINHA, cor, TEXTO);
    if (state.isMirror) {
        write(image, left, Y_INFO + 5 * LINHA, "É UM ESPELHO: SEGUE O ORIGINAL", DESTAQUE);
    }

    // ---- títulos das seções
    write(image, left, Y_TITULO_MOVER, "MOVER (TRANSLAÇÃO)", DESTAQUE);
    write(image, left, Y_PASSO + 6, "PASSO", TEXTO);
    write(image, left, Y_TITULO_COR, "COR: CLIQUE OU ARRASTE NAS BARRAS", DESTAQUE);
    drawSliders(image, left, state.color);
    write(image, left, Y_CORES - 11, "ATALHOS", CINZA);

    // ---- botões
    std::vector<PanelButton> lista = buttons(state);
    for (int i = 0; i < (int)lista.size(); i++) {
        const PanelButton& b = lista[i];
        int x0 = left + b.x0;
        int x1 = left + b.x1;

        if (b.swatch >= 0) {
            // Quadradinho da paleta; o escolhido ganha uma moldura branca.
            if (b.active) {
                fillRectangle(image, x0 - 2, b.y0 - 2, x1 + 2, b.y1 + 2, MOLDURA);
            }
            Color c = paletteColor(b.swatch);
            unsigned char rgb[3] = {(unsigned char)(c.r * 255.0f), (unsigned char)(c.g * 255.0f),
                                    (unsigned char)(c.b * 255.0f)};
            fillRectangle(image, x0, b.y0, x1, b.y1, rgb);
            continue;
        }

        fillRectangle(image, x0, b.y0, x1, b.y1, b.active ? BOTAO_ATIVO : BOTAO);
        // Texto centralizado no botão.
        std::string texto = PixelFont::toPanelText(b.label);
        int largura = PixelFont::textWidth(texto, 1);
        int tx = x0 + (x1 - x0 - largura) / 2;
        int ty = b.y0 + (b.y1 - b.y0 - PixelFont::GLYPH_HEIGHT) / 2;
        PixelFont::drawText(image, tx, ty, texto, TEXTO, 1);
    }

    drawHelp(image, left);
}

bool EditPanel::findButton(const EditPanelState& state, const std::string& label, int& x,
                           int& y) {
    std::vector<PanelButton> lista = buttons(state);
    for (int i = 0; i < (int)lista.size(); i++) {
        if (lista[i].label == label) {
            x = (lista[i].x0 + lista[i].x1) / 2;
            y = (lista[i].y0 + lista[i].y1) / 2;
            return true;
        }
    }
    return false;
}

bool EditPanel::hit(int x, int y, const EditPanelState& state, EditClick& click) {
    // Barras de cor: a faixa de cada barra (com 3 pixels de folga em cima e
    // embaixo, para ficar fácil de acertar).
    if (state.hasSelection && x >= BARRA_X0 - 3 && x < BARRA_X0 + BARRA_LARGURA + 3) {
        for (int c = 0; c < 3; c++) {
            int y0 = Y_BARRAS + c * BARRA_ESPACO;
            if (y >= y0 - 3 && y < y0 + BARRA_ALTURA + 3) {
                click.action = EditAction::SetChannel;
                click.channel = c;
                click.value = sliderValue(x);
                return true;
            }
        }
    }

    std::vector<PanelButton> lista = buttons(state);
    for (int i = 0; i < (int)lista.size(); i++) {
        const PanelButton& b = lista[i];
        if (x >= b.x0 && x < b.x1 && y >= b.y0 && y < b.y1) {
            click = b.click;
            return true;
        }
    }
    return false;
}
