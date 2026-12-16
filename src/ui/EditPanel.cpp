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
static const unsigned char CAMPO[3] = {16, 17, 24};  // fundo dos campos de texto

static const int MARGEM = 8;
static const int LINHA = 10;  // altura de uma linha de texto (7 da letra + 3 de espaço)
static const int MAX_CARACTERES = (EditPanel::WIDTH - 2 * MARGEM) / (PixelFont::GLYPH_WIDTH + 1);
static const int LARGURA_UTIL = EditPanel::WIDTH - 2 * MARGEM;

// Altura (y) de cada parte do painel. Fixas, para os botões não "pularem".
static const int Y_PAGINAS = 4;     // OBJETO, CÂMERA, LUZES, AJUDA (altura 16)
static const int Y_PAGINA = 26;     // onde começa o conteúdo das páginas CÂMERA, LUZES e AJUDA

// Página OBJETO.
static const int Y_TITULO = 26;
static const int Y_NOME = 38;       // até 2 linhas
static const int Y_INFO = 60;       // 7 linhas
static const int Y_MODO = 132;
static const int Y_ABAS = 154;      // duas fileiras de abas (altura 16 cada)
static const int Y_ABAS_2 = 173;
static const int Y_CONTEUDO = 194;  // onde começa o conteúdo da aba aberta
static const int Y_VOLTAR = 400;    // sempre visíveis, embaixo das abas
static const int Y_DESMARCAR = 424;

// Aba Cor.
static const int Y_TITULO_COR = Y_CONTEUDO;
static const int Y_BARRAS = Y_CONTEUDO + 14;  // 3 barras (R, G, B), uma a cada 18 pixels
static const int Y_CORES = Y_BARRAS + 66;     // atalhos da paleta
static const int Y_COR_ORIGINAL = Y_CORES + 26;

// Abas Mover, Girar, Escalar e Cisalhar (alturas relativas a Y_CONTEUDO).
static const int Y_CAMPOS = Y_CONTEUDO + 12;      // primeira fileira de campos
static const int Y_CAMPOS_2 = Y_CONTEUDO + 34;    // segunda fileira (cisalhamento)
static const int ALTURA_CAMPO = 18;
static const int Y_BOTAO_ACAO = Y_CONTEUDO + 36;  // botão "IR PARA", "APLICAR ESCALA"
static const int Y_GRAUS = Y_CONTEUDO + 36;       // o campo do ângulo
static const int Y_PREVIA = Y_CONTEUDO + 60;
static const int Y_TITULO_2 = Y_CONTEUDO + 66;    // segundo título da aba
static const int Y_BOTOES_2 = Y_CONTEUDO + 78;    // fileira de botões
static const int Y_PASSO = Y_CONTEUDO + 106;

// O "ponto fixo" (em torno de onde se gira, escala e cisalha): título, campos e
// os botões CENTRO e PONTO CLICADO. A altura muda de aba para aba.
static const int Y_PIVO_GIRAR = Y_CONTEUDO + 74;
static const int Y_PIVO_ESCALA = Y_CONTEUDO + 110;
static const int Y_PIVO_CISALHAR = Y_CONTEUDO + 138;

// Aba Espelho.
static const int Y_ESPELHO_PONTO = Y_CONTEUDO + 24;
static const int Y_ESPELHO_NORMAL = Y_CONTEUDO + 60;
static const int Y_ESPELHO_BOTOES = Y_CONTEUDO + 84;

// Página CÂMERA.
static const int Y_CAM_EYE = Y_PAGINA + 26;
static const int Y_CAM_AT = Y_PAGINA + 62;
static const int Y_CAM_UP = Y_PAGINA + 98;
static const int Y_CAM_D = Y_PAGINA + 134;
static const int Y_CAM_JANELA_Y = Y_PAGINA + 156;
static const int Y_CAM_APLICAR = Y_PAGINA + 180;
static const int Y_CAM_INFO = Y_PAGINA + 210;

// Página LUZES.
static const int Y_LUZ_BOTOES = Y_PAGINA + 12;
static const int Y_LUZ_NOME = Y_PAGINA + 36;
static const int Y_LUZ_COR = Y_PAGINA + 62;
static const int Y_LUZ_POSICAO = Y_PAGINA + 98;
static const int Y_LUZ_DIRECAO = Y_PAGINA + 134;
static const int Y_LUZ_ANGULOS = Y_PAGINA + 170;
static const int Y_LUZ_APLICAR = Y_PAGINA + 196;
static const int Y_LUZ_ORIGINAIS = Y_PAGINA + 220;
static const int Y_LUZ_TEXTO = Y_PAGINA + 248;
static const int Y_LUZ_CENARIO = Y_PAGINA + 346;  // o que a luz é no cenário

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

// ------------------------------------------------------------------ abas

bool EditPanel::isObjectTab(EditTab tab) {
    return tab != EditTab::Camera && tab != EditTab::Light && tab != EditTab::Help;
}

const char* EditPanel::tabName(EditTab tab) {
    switch (tab) {
        case EditTab::Move: return "MOVER";
        case EditTab::Rotate: return "GIRAR";
        case EditTab::Scale: return "ESCALA";
        case EditTab::Shear: return "CISALHAR";
        case EditTab::Mirror: return "ESPELHO";
        case EditTab::Color: return "COR";
        case EditTab::Camera: return "CÂMERA";
        case EditTab::Light: return "LUZES";
        case EditTab::Help: return "AJUDA";
    }
    return "";
}

int EditPanel::pivotField(EditTab tab) {
    if (tab == EditTab::Rotate) return 4;  // depois do eixo (3) e dos graus (1)
    if (tab == EditTab::Scale) return 3;   // depois dos 3 fatores
    if (tab == EditTab::Shear) return 6;   // depois dos 6 fatores
    if (tab == EditTab::Mirror) return 0;  // o ponto do plano vem primeiro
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

static EditClick tabClick(EditTab tab) {
    EditClick c;
    c.action = EditAction::SetTab;
    c.tab = tab;
    return c;
}

// ------------------------------------------------------------------ campos de texto
// Um campo: retângulo e o rótulo escrito à esquerda dele.
struct PanelField {
    int x0, y0, x1, y1;
    std::string label;
};

static const int LARGURA_COLUNA = 77;

// Um campo na coluna col (0 a 2) da fileira que começa em y.
static PanelField makeField(int col, int y, const std::string& label) {
    PanelField f;
    int gx = MARGEM + col * (LARGURA_COLUNA + 6);
    int larguraRotulo = (int)label.size() * (PixelFont::GLYPH_WIDTH + 1) + 4;
    f.x0 = gx + larguraRotulo;
    f.x1 = gx + LARGURA_COLUNA;
    f.y0 = y;
    f.y1 = y + ALTURA_CAMPO;
    f.label = label;
    return f;
}

// Três campos X, Y, Z lado a lado.
static void addXYZ(std::vector<PanelField>& lista, int y) {
    lista.push_back(makeField(0, y, "X"));
    lista.push_back(makeField(1, y, "Y"));
    lista.push_back(makeField(2, y, "Z"));
}

// Os campos da aba aberta, na ordem dos índices (o campo i é lista[i]).
// Na aba LUZES a lista depende do tipo da luz escolhida.
static std::vector<PanelField> fields(EditTab tab, LightKind kind) {
    std::vector<PanelField> lista;
    if (tab == EditTab::Move) {
        addXYZ(lista, Y_CAMPOS);
    } else if (tab == EditTab::Rotate) {
        addXYZ(lista, Y_CAMPOS);  // 0 a 2: o eixo
        PanelField graus;         // 3: o ângulo
        graus.label = "GRAUS";
        graus.x0 = MARGEM + 34;
        graus.x1 = MARGEM + 34 + 76;
        graus.y0 = Y_GRAUS;
        graus.y1 = Y_GRAUS + ALTURA_CAMPO;
        lista.push_back(graus);
        addXYZ(lista, Y_PIVO_GIRAR + 12);  // 4 a 6: o ponto fixo
    } else if (tab == EditTab::Scale) {
        addXYZ(lista, Y_CAMPOS);             // 0 a 2: os fatores
        addXYZ(lista, Y_PIVO_ESCALA + 12);   // 3 a 5: o ponto fixo
    } else if (tab == EditTab::Shear) {
        const char* nomes[6] = {"XY", "XZ", "YX", "YZ", "ZX", "ZY"};
        for (int i = 0; i < 6; i++) {
            lista.push_back(makeField(i % 3, i < 3 ? Y_CAMPOS : Y_CAMPOS_2, nomes[i]));
        }
        addXYZ(lista, Y_PIVO_CISALHAR + 12);  // 6 a 8: o ponto fixo
    } else if (tab == EditTab::Mirror) {
        addXYZ(lista, Y_ESPELHO_PONTO);   // 0 a 2: o ponto P0 do plano
        addXYZ(lista, Y_ESPELHO_NORMAL);  // 3 a 5: a normal N do plano
    } else if (tab == EditTab::Camera) {
        addXYZ(lista, Y_CAM_EYE);  // 0 a 2: Eye
        addXYZ(lista, Y_CAM_AT);   // 3 a 5: At
        addXYZ(lista, Y_CAM_UP);   // 6 a 8: Up
        lista.push_back(makeField(0, Y_CAM_D, "D"));            // 9
        lista.push_back(makeField(1, Y_CAM_D, "XMIN"));         // 10
        lista.push_back(makeField(2, Y_CAM_D, "XMAX"));         // 11
        lista.push_back(makeField(1, Y_CAM_JANELA_Y, "YMIN"));  // 12
        lista.push_back(makeField(2, Y_CAM_JANELA_Y, "YMAX"));  // 13
    } else if (tab == EditTab::Light) {
        // 0 a 2: a intensidade (R, G, B), em todas as luzes.
        lista.push_back(makeField(0, Y_LUZ_COR, "R"));
        lista.push_back(makeField(1, Y_LUZ_COR, "G"));
        lista.push_back(makeField(2, Y_LUZ_COR, "B"));
        if (kind == LightKind::Point || kind == LightKind::Spot) {
            addXYZ(lista, Y_LUZ_POSICAO);  // 3 a 5: a posição
        }
        if (kind == LightKind::Directional) {
            addXYZ(lista, Y_LUZ_POSICAO);  // 3 a 5: a direção até a luz
        }
        if (kind == LightKind::Spot) {
            addXYZ(lista, Y_LUZ_DIRECAO);  // 6 a 8: para onde o spot aponta
            lista.push_back(makeField(0, Y_LUZ_ANGULOS, "INT"));  // 9: ângulo interno
            lista.push_back(makeField(1, Y_LUZ_ANGULOS, "EXT"));  // 10: ângulo externo
        }
    }
    return lista;
}

static std::vector<PanelField> fields(const EditPanelState& state) {
    return fields(state.tab, state.lightKind);
}

int EditPanel::fieldCount(EditTab tab, LightKind kind) {
    return (int)fields(tab, kind).size();
}

// ------------------------------------------------------------------ lista de botões

// Seis botões lado a lado (X-, X+, Y-, Y+, Z-, Z+) que pedem a ação action.
static void addAxisButtons(std::vector<PanelButton>& lista, int y, EditAction action) {
    const char* rotulos[6] = {"X-", "X+", "Y-", "Y+", "Z-", "Z+"};
    float direcoes[6][3] = {{-1, 0, 0}, {1, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}};
    int espaco = 4;
    int w = (LARGURA_UTIL - 5 * espaco) / 6;
    for (int i = 0; i < 6; i++) {
        int x0 = MARGEM + i * (w + espaco);
        EditClick c = moveClick(direcoes[i][0], direcoes[i][1], direcoes[i][2]);
        c.action = action;
        lista.push_back(makeButton(x0, y, x0 + w, y + 22, rotulos[i], c, false));
    }
}

// Os botões CENTRO e PONTO CLICADO, embaixo dos campos do ponto fixo.
static void addPivotButtons(std::vector<PanelButton>& lista, int yTitulo) {
    int y = yTitulo + 36;
    int metade = (LARGURA_UTIL - 6) / 2;
    lista.push_back(makeButton(MARGEM, y, MARGEM + metade, y + 18, "CENTRO",
                               simpleClick(EditAction::PivotCenter), false));
    lista.push_back(makeButton(MARGEM + metade + 6, y, MARGEM + LARGURA_UTIL, y + 18,
                               "PONTO CLICADO", simpleClick(EditAction::PivotPick), false));
}

// A lista de botões. É usada tanto para desenhar quanto para saber onde o
// clique caiu, assim as duas coisas nunca ficam diferentes.
static std::vector<PanelButton> buttons(const EditPanelState& state) {
    std::vector<PanelButton> lista;

    // As páginas, sempre visíveis: OBJETO volta para a última aba do objeto.
    const char* paginas[4] = {"OBJETO", "CÂMERA", "LUZES", "AJUDA"};
    EditTab destinos[4] = {state.objectTab, EditTab::Camera, EditTab::Light, EditTab::Help};
    int wPagina = (LARGURA_UTIL - 3 * 4) / 4;
    for (int i = 0; i < 4; i++) {
        int x0 = MARGEM + i * (wPagina + 4);
        bool ativa = (i == 0) ? EditPanel::isObjectTab(state.tab) : state.tab == destinos[i];
        lista.push_back(makeButton(x0, Y_PAGINAS, x0 + wPagina, Y_PAGINAS + 16, paginas[i],
                                   tabClick(destinos[i]), ativa));
    }

    if (state.tab == EditTab::Camera) {
        lista.push_back(makeButton(MARGEM, Y_CAM_APLICAR, MARGEM + LARGURA_UTIL,
                                   Y_CAM_APLICAR + 20, "APLICAR CÂMERA",
                                   simpleClick(EditAction::CameraApply), false));
        return lista;
    }
    if (state.tab == EditTab::Light) {
        // Um botão por luz, todos do mesmo tamanho; a escolhida em destaque.
        int n = (int)state.lightShortNames.size();
        if (n > 0) {
            int espaco = 4;
            int w = (LARGURA_UTIL - (n - 1) * espaco) / n;
            for (int i = 0; i < n; i++) {
                int x0 = MARGEM + i * (w + espaco);
                EditClick c;
                c.action = EditAction::SelectLight;
                c.light = i;
                lista.push_back(makeButton(x0, Y_LUZ_BOTOES, x0 + w, Y_LUZ_BOTOES + 18,
                                           state.lightShortNames[i], c, state.light == i));
            }
            lista.push_back(makeButton(MARGEM, Y_LUZ_APLICAR, MARGEM + LARGURA_UTIL,
                                       Y_LUZ_APLICAR + 20, "APLICAR NA LUZ",
                                       simpleClick(EditAction::LightApply), false));
        }
        lista.push_back(makeButton(MARGEM, Y_LUZ_ORIGINAIS, MARGEM + LARGURA_UTIL,
                                   Y_LUZ_ORIGINAIS + 20, "LUZES ORIGINAIS",
                                   simpleClick(EditAction::LightsReset), false));
        return lista;
    }
    if (state.tab == EditTab::Help || !state.hasSelection) {
        return lista;
    }

    // ---- página OBJETO, com um objeto selecionado
    // Objeto inteiro ou só a peça clicada: dois botões, o escolhido em destaque.
    int metade = (LARGURA_UTIL - 6) / 2;
    std::string inteiro = "INTEIRO (" + std::to_string(state.groupSize) +
                          (state.groupSize == 1 ? " PEÇA)" : " PEÇAS)");
    lista.push_back(makeButton(MARGEM, Y_MODO, MARGEM + metade, Y_MODO + 18, inteiro,
                               simpleClick(EditAction::SelectWhole), state.wholeObject));
    lista.push_back(makeButton(MARGEM + metade + 6, Y_MODO, MARGEM + LARGURA_UTIL, Y_MODO + 18,
                               "SÓ ESTA PEÇA", simpleClick(EditAction::SelectPiece),
                               !state.wholeObject));

    // As seis abas do objeto, em duas fileiras de três.
    int wAba = (LARGURA_UTIL - 2 * 4) / 3;
    for (int i = 0; i < 6; i++) {
        EditTab tab = (EditTab)i;
        int x0 = MARGEM + (i % 3) * (wAba + 4);
        int y0 = i < 3 ? Y_ABAS : Y_ABAS_2;
        lista.push_back(makeButton(x0, y0, x0 + wAba, y0 + 16, EditPanel::tabName(tab),
                                   tabClick(tab), state.tab == tab));
    }

    // O conteúdo de cada aba.
    if (state.tab == EditTab::Move) {
        lista.push_back(makeButton(MARGEM, Y_BOTAO_ACAO, MARGEM + LARGURA_UTIL, Y_BOTAO_ACAO + 20,
                                   "IR PARA A POSIÇÃO", simpleClick(EditAction::MoveTo), false));
        addAxisButtons(lista, Y_BOTOES_2, EditAction::Move);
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
    } else if (state.tab == EditTab::Rotate) {
        lista.push_back(makeButton(MARGEM + 120, Y_GRAUS, MARGEM + LARGURA_UTIL,
                                   Y_GRAUS + ALTURA_CAMPO, "GIRAR",
                                   simpleClick(EditAction::RotateApply), false));
        addPivotButtons(lista, Y_PIVO_GIRAR);
        addAxisButtons(lista, Y_PIVO_GIRAR + 74, EditAction::RotateAxis);
    } else if (state.tab == EditTab::Scale) {
        lista.push_back(makeButton(MARGEM, Y_BOTAO_ACAO, MARGEM + LARGURA_UTIL, Y_BOTAO_ACAO + 20,
                                   "APLICAR ESCALA", simpleClick(EditAction::ScaleApply), false));
        const char* textos[4] = {"-10%", "+10%", "X2", "X0.5"};
        float fatores[4] = {0.9f, 1.1f, 2.0f, 0.5f};
        int espaco = 4;
        int w = (LARGURA_UTIL - 3 * espaco) / 4;
        for (int i = 0; i < 4; i++) {
            int x0 = MARGEM + i * (w + espaco);
            EditClick c;
            c.action = EditAction::ScaleUniform;
            c.factor = fatores[i];
            lista.push_back(makeButton(x0, Y_BOTOES_2, x0 + w, Y_BOTOES_2 + 22, textos[i], c, false));
        }
        addPivotButtons(lista, Y_PIVO_ESCALA);
    } else if (state.tab == EditTab::Shear) {
        lista.push_back(makeButton(MARGEM, Y_CAMPOS_2 + 24, MARGEM + LARGURA_UTIL, Y_CAMPOS_2 + 44,
                                   "APLICAR CISALHAMENTO", simpleClick(EditAction::ShearApply),
                                   false));
        addPivotButtons(lista, Y_PIVO_CISALHAR);
    } else if (state.tab == EditTab::Mirror) {
        int y = Y_ESPELHO_BOTOES;
        lista.push_back(makeButton(MARGEM, y, MARGEM + LARGURA_UTIL, y + 18,
                                   "PLANO NO PONTO CLICADO",
                                   simpleClick(EditAction::MirrorPlanePick), false));
        lista.push_back(makeButton(MARGEM, y + 24, MARGEM + LARGURA_UTIL, y + 44,
                                   "ESPELHAR O PRÓPRIO OBJETO",
                                   simpleClick(EditAction::MirrorSelf), false));
        lista.push_back(makeButton(MARGEM, y + 48, MARGEM + LARGURA_UTIL, y + 68,
                                   "CRIAR CÓPIA ESPELHADA",
                                   simpleClick(EditAction::MirrorCopy), false));
    } else {
        // Atalhos da paleta: 8 quadradinhos coloridos.
        int lado = 26;
        int espacoCor = (LARGURA_UTIL - EditPanel::COLOR_COUNT * lado) / (EditPanel::COLOR_COUNT - 1);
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
        lista.push_back(makeButton(MARGEM, Y_COR_ORIGINAL, MARGEM + LARGURA_UTIL, Y_COR_ORIGINAL + 20,
                                   "COR ORIGINAL", simpleClick(EditAction::ResetColor),
                                   !state.hasOwnColor && !state.inheritsColor));
    }

    // Sempre visíveis.
    lista.push_back(makeButton(MARGEM, Y_VOLTAR, MARGEM + LARGURA_UTIL, Y_VOLTAR + 20,
                               "VOLTAR AO LUGAR", simpleClick(EditAction::ResetPosition), false));
    lista.push_back(makeButton(MARGEM, Y_DESMARCAR, MARGEM + LARGURA_UTIL, Y_DESMARCAR + 20,
                               "DESMARCAR", simpleClick(EditAction::Deselect), false));
    return lista;
}

// Os campos aparecem (e podem ser clicados) quando a aba deles está visível.
static bool fieldsVisible(const EditPanelState& state) {
    if (state.tab == EditTab::Camera) return true;
    if (state.tab == EditTab::Light) return state.light >= 0;
    if (state.tab == EditTab::Help) return false;
    return state.hasSelection;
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

static void drawHelp(Image& image, int left, int y) {
    write(image, left, y, "TECLAS E MOUSE", DESTAQUE);
    write(image, left, y + LINHA, "SETAS: GIRAM A VISTA (BOTÃO DIREITO", CINZA);
    write(image, left, y + 2 * LINHA, "+ ARRASTAR TAMBÉM). W A S D: ANDA", CINZA);
    write(image, left, y + 3 * LINHA, "Q / E: SOBE / DESCE", CINZA);
    write(image, left, y + 4 * LINHA, "SHIFT+SETAS, PGUP/PGDN: MOVEM O OBJETO", CINZA);
    write(image, left, y + 5 * LINHA, "RODA DO MOUSE OU + / -: ZOOM", CINZA);
    write(image, left, y + 6 * LINHA, "1 A 8: PROJEÇÃO    0: VISTA INICIAL", CINZA);
    write(image, left, y + 7 * LINHA, "CLIQUE NA CENA: SELECIONA (PICK)", CINZA);
    write(image, left, y + 8 * LINHA, "P: SALVA A IMAGEM    R: RESETA A CENA", CINZA);
    write(image, left, y + 9 * LINHA, "F OU F11: TELA CHEIA    ESC: FECHA", CINZA);
}

// Título do ponto fixo (o ponto em torno do qual a transformação acontece).
static void drawPivotTitle(Image& image, int left, int y) {
    write(image, left, y, "EM TORNO DO PONTO (VAZIO = CENTRO)", DESTAQUE);
}

// Página CÂMERA: títulos de cada fileira de campos e a explicação do lookAt.
static void drawCameraPage(Image& image, int left, const EditPanelState& state) {
    write(image, left, Y_PAGINA, "CÂMERA: DIGITE E APERTE ENTER", DESTAQUE);
    write(image, left, Y_CAM_EYE - 12, "EYE (ONDE ESTÁ O OLHO)", TEXTO);
    write(image, left, Y_CAM_AT - 12, "AT (PONTO PARA ONDE OLHA)", TEXTO);
    write(image, left, Y_CAM_UP - 12, "UP (VETOR PARA CIMA, NÃO É PONTO)", TEXTO);
    write(image, left, Y_CAM_D - 12, "D (DISTÂNCIA FOCAL) E JANELA", TEXTO);
    int y = Y_CAM_INFO;
    write(image, left, y, "U = " + formatVector(state.cameraU), CINZA);
    write(image, left, y + LINHA, "V = " + formatVector(state.cameraV), CINZA);
    write(image, left, y + 2 * LINHA, "W = " + formatVector(state.cameraW), CINZA);
    write(image, left, y + 4 * LINHA, "W = (EYE - AT) / |EYE - AT|", CINZA);
    write(image, left, y + 5 * LINHA, "U = UP X W (NORMALIZADO)   V = W X U", CINZA);
    write(image, left, y + 6 * LINHA, "UP NÃO PODE SER PARALELO A EYE - AT", CINZA);
    write(image, left, y + 8 * LINHA,
          state.projectionName + "   ZOOM " + formatNumber(state.zoom) + "X", TEXTO);
    write(image, left, y + 9 * LINHA, "W A S D E AS SETAS TAMBÉM MUDAM ISSO", CINZA);
}

// Página LUZES: o nome e os títulos dos campos da luz escolhida e a explicação da sombra.
static void drawLightPage(Image& image, int left, const EditPanelState& state) {
    write(image, left, Y_PAGINA, "LUZES: ESCOLHA UMA E DIGITE", DESTAQUE);
    if (state.light < 0) {
        write(image, left, Y_LUZ_NOME, "A CENA NÃO TEM LUZES", TEXTO);
        return;
    }
    std::string tipo;
    if (state.lightKind == LightKind::Ambient) tipo = ": CLAREIA TUDO POR IGUAL";
    if (state.lightKind == LightKind::Directional) tipo = ": DIRECIONAL (PARALELA)";
    if (state.lightKind == LightKind::Point) tipo = ": PONTUAL (TODA DIREÇÃO)";
    if (state.lightKind == LightKind::Spot) tipo = ": SPOT (CONE DE LUZ)";
    write(image, left, Y_LUZ_NOME, state.lightName + tipo, TEXTO);
    write(image, left, Y_LUZ_COR - 12, "INTENSIDADE R, G, B (0 = APAGADA)", TEXTO);
    if (state.lightKind == LightKind::Point || state.lightKind == LightKind::Spot) {
        write(image, left, Y_LUZ_POSICAO - 12, "POSIÇÃO DA LUZ", TEXTO);
    }
    if (state.lightKind == LightKind::Directional) {
        write(image, left, Y_LUZ_POSICAO - 12, "DIREÇÃO DO PONTO ATÉ A LUZ", TEXTO);
    }
    if (state.lightKind == LightKind::Spot) {
        write(image, left, Y_LUZ_DIRECAO - 12, "DIREÇÃO PARA ONDE O SPOT APONTA", TEXTO);
        write(image, left, Y_LUZ_ANGULOS - 12, "ABERTURA EM GRAUS (A PARTIR DO EIXO)", TEXTO);
    }

    // O que a luz é no cenário e onde ela aparece marcada na cena.
    int yCenario = Y_LUZ_CENARIO;
    if (!state.lightAbout.empty()) {
        write(image, left, yCenario, "NO CENÁRIO:", DESTAQUE);
        const std::vector<std::string> linhas =
            PixelFont::wrap(PixelFont::toPanelText(state.lightAbout), MAX_CARACTERES);
        for (int i = 0; i < (int)linhas.size() && i < 3; i++) {
            write(image, left, yCenario + (i + 1) * LINHA, linhas[i], TEXTO);
        }
        yCenario = yCenario + 4 * LINHA + 4;
    }
    if (state.lightKind == LightKind::Point || state.lightKind == LightKind::Spot) {
        write(image, left, yCenario, "NA CENA: CÍRCULO COM O NOME", CINZA);
        write(image, left, yCenario + LINHA, "(AMARELO = A ESCOLHIDA)", CINZA);
    } else {
        write(image, left, yCenario, "SEM POSIÇÃO: NÃO APARECE MARCADA", CINZA);
        write(image, left, yCenario + LINHA, "NA CENA.", CINZA);
    }

    int y = Y_LUZ_TEXTO;
    if (state.lightKind == LightKind::Ambient) {
        write(image, left, y, "A AMBIENTE NÃO FAZ SOMBRA: ELA SÓ", CINZA);
        write(image, left, y + LINHA, "CLAREIA AS PARTES ESCURAS (KA * IA).", CINZA);
        return;
    }
    write(image, left, y, "SOMBRA: DE CADA PONTO SAI UM RAIO ATÉ", CINZA);
    write(image, left, y + LINHA, "A LUZ. SE ELE BATE EM UM OBJETO ANTES,", CINZA);
    write(image, left, y + 2 * LINHA, "ESSA LUZ NÃO CONTA ALI (FICA SÓ A", CINZA);
    write(image, left, y + 3 * LINHA, "AMBIENTE). MUDAR A POSIÇÃO OU A", CINZA);
    write(image, left, y + 4 * LINHA, "DIREÇÃO DA LUZ MUDA A SOMBRA.", CINZA);
    if (state.lightKind == LightKind::Spot) {
        write(image, left, y + 6 * LINHA, "DENTRO DO INTERNO: LUZ CHEIA.", CINZA);
        write(image, left, y + 7 * LINHA, "ENTRE INTERNO E EXTERNO: ENFRAQUECE.", CINZA);
        write(image, left, y + 8 * LINHA, "FORA DO EXTERNO: NÃO ILUMINA.", CINZA);
    }
}

void EditPanel::draw(Image& image, int left, const EditPanelState& state) {
    fillRectangle(image, left, 0, left + WIDTH, image.height, FUNDO);
    // Linha separando a cena do painel.
    fillRectangle(image, left, 0, left + 2, image.height, BOTAO);

    if (state.tab == EditTab::Camera) {
        drawCameraPage(image, left, state);
    } else if (state.tab == EditTab::Light) {
        drawLightPage(image, left, state);
    } else if (state.tab == EditTab::Help) {
        write(image, left, Y_PAGINA, "AJUDA", DESTAQUE);
        write(image, left, Y_PAGINA + 14, "OBJETO: CLIQUE EM UM OBJETO DA CENA E", TEXTO);
        write(image, left, Y_PAGINA + 14 + LINHA, "USE AS ABAS (MOVER, GIRAR, ESCALA,", TEXTO);
        write(image, left, Y_PAGINA + 14 + 2 * LINHA, "CISALHAR, ESPELHO E COR).", TEXTO);
        write(image, left, Y_PAGINA + 14 + 4 * LINHA, "CÂMERA: DIGITE EYE, AT, UP, D E A", TEXTO);
        write(image, left, Y_PAGINA + 14 + 5 * LINHA, "JANELA.", TEXTO);
        write(image, left, Y_PAGINA + 14 + 7 * LINHA, "LUZES: MEXA EM QUALQUER LUZ SEM", TEXTO);
        write(image, left, Y_PAGINA + 14 + 8 * LINHA, "PRECISAR CLICAR NELA.", TEXTO);
        write(image, left, Y_PAGINA + 14 + 10 * LINHA, "NOS CAMPOS: ENTER APLICA, TAB VAI AO", TEXTO);
        write(image, left, Y_PAGINA + 14 + 11 * LINHA, "PRÓXIMO, ESC SAI.", TEXTO);
        drawHelp(image, left, Y_PAGINA + 14 + 14 * LINHA);
    } else if (!state.hasSelection) {
        write(image, left, Y_TITULO, "PICK", DESTAQUE);
        write(image, left, Y_NOME, "CLIQUE EM UM OBJETO DA CENA PARA", TEXTO);
        write(image, left, Y_NOME + LINHA, "VER AS INFORMAÇÕES DELE, MOVÊ-LO", TEXTO);
        write(image, left, Y_NOME + 2 * LINHA, "E MUDAR A COR DELE.", TEXTO);
        write(image, left, Y_NOME + 4 * LINHA, "O OBJETO ESCOLHIDO GANHA UM", CINZA);
        write(image, left, Y_NOME + 5 * LINHA, "CONTORNO AMARELO.", CINZA);
        write(image, left, Y_NOME + 7 * LINHA, "CÂMERA E LUZES: USE AS PÁGINAS LÁ", CINZA);
        write(image, left, Y_NOME + 8 * LINHA, "EM CIMA (NÃO PRECISA DE PICK).", CINZA);
        drawHelp(image, left, image.height - MARGEM - 10 * LINHA);
    } else {
        // ---- informações do pick
        write(image, left, Y_TITULO, "OBJETO SELECIONADO (PICK)", DESTAQUE);
        std::vector<std::string> linhas =
            PixelFont::wrap(PixelFont::toPanelText(state.name), MAX_CARACTERES);
        for (int i = 0; i < (int)linhas.size() && i < 2; i++) {
            write(image, left, Y_NOME + i * LINHA, linhas[i], TEXTO);
        }

        write(image, left, Y_INFO, "PONTO    " + formatVector(state.point), TEXTO);
        write(image, left, Y_INFO + LINHA, "NORMAL   " + formatVector(state.normal), TEXTO);
        write(image, left, Y_INFO + 2 * LINHA, "DISTÂNCIA (T DO RAIO)  " + formatNumber(state.distance),
              TEXTO);
        write(image, left, Y_INFO + 3 * LINHA,
              "DIST. AO OLHO |P - EYE|  " + formatNumber(state.eyeDistance), TEXTO);
        write(image, left, Y_INFO + 4 * LINHA, "DESLOC.  " + formatVector(state.offset), TEXTO);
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
        write(image, left, Y_INFO + 5 * LINHA, cor, TEXTO);
        if (state.isMirror) {
            write(image, left, Y_INFO + 6 * LINHA, "É UM ESPELHO: SEGUE O ORIGINAL", DESTAQUE);
        } else if (state.isCopy) {
            write(image, left, Y_INFO + 6 * LINHA, "CÓPIA ESPELHADA: SEGUE O ORIGINAL", DESTAQUE);
        } else if (state.hasTransform) {
            write(image, left, Y_INFO + 6 * LINHA, "TEM GIRO, ESCALA OU CISALHAMENTO", CINZA);
        }

        // ---- o conteúdo da aba aberta (títulos e textos de apoio)
        if (state.tab == EditTab::Move) {
            write(image, left, Y_CONTEUDO, "POSIÇÃO DO CENTRO (DIGITE X, Y, Z)", DESTAQUE);
            write(image, left, Y_TITULO_2, "MOVER (TRANSLAÇÃO)", DESTAQUE);
            write(image, left, Y_PASSO + 6, "PASSO", TEXTO);
        } else if (state.tab == EditTab::Rotate) {
            write(image, left, Y_CONTEUDO, "GIRAR (QUATÉRNIO): EIXO E GRAUS", DESTAQUE);
            write(image, left, Y_PREVIA, state.preview, CINZA);
            drawPivotTitle(image, left, Y_PIVO_GIRAR);
            write(image, left, Y_PIVO_GIRAR + 62, "GIRAR PELOS GRAUS ACIMA EM TORNO DE:", DESTAQUE);
            write(image, left, Y_PIVO_GIRAR + 102, "P' = C + Q (P - C) Q*   (C = O PONTO)", CINZA);
        } else if (state.tab == EditTab::Scale) {
            write(image, left, Y_CONTEUDO, "ESCALA (FATOR EM X, Y, Z)", DESTAQUE);
            write(image, left, Y_TITULO_2, "ESCALA UNIFORME", DESTAQUE);
            drawPivotTitle(image, left, Y_PIVO_ESCALA);
            write(image, left, Y_PIVO_ESCALA + 62, "VALE PARA ESFERA E CONE: O RAIO VOLTA", CINZA);
            write(image, left, Y_PIVO_ESCALA + 72, "AO OBJETO PELA INVERSA M^-1 E A", CINZA);
            write(image, left, Y_PIVO_ESCALA + 82, "NORMAL USA (M^-1)^T.", CINZA);
        } else if (state.tab == EditTab::Shear) {
            write(image, left, Y_CONTEUDO, "CISALHAMENTO (6 FATORES)", DESTAQUE);
            int y = Y_CAMPOS_2 + 52;
            write(image, left, y, "X' = X + XY * Y + XZ * Z", CINZA);
            write(image, left, y + LINHA, "Y' = Y + YX * X + YZ * Z", CINZA);
            write(image, left, y + 2 * LINHA, "Z' = Z + ZX * X + ZY * Y", CINZA);
            write(image, left, y + 3 * LINHA, "1A LETRA: QUEM MUDA. 2A: DE QUEM DEPENDE", CINZA);
            write(image, left, y + 4 * LINHA, "EX.: XY = 0.5 INCLINA PARA +X AO SUBIR", CINZA);
            drawPivotTitle(image, left, Y_PIVO_CISALHAR);
        } else if (state.tab == EditTab::Mirror) {
            write(image, left, Y_CONTEUDO, "ESPELHO: PLANO = PONTO P0 + NORMAL N", DESTAQUE);
            write(image, left, Y_ESPELHO_PONTO - 12, "PONTO P0 DO PLANO (VAZIO = CENTRO)", TEXTO);
            write(image, left, Y_ESPELHO_NORMAL - 12, "NORMAL N DO PLANO (NÃO PODE SER NULA)",
                  TEXTO);
            int y = Y_ESPELHO_BOTOES + 76;
            write(image, left, y, "P' = P - 2 ((P - P0) . N) N", CINZA);
            write(image, left, y + LINHA, "PRÓPRIO: ELE VAI PARA O OUTRO LADO.", CINZA);
            write(image, left, y + 2 * LINHA, "CÓPIA: OBJETO NOVO QUE SEGUE O", CINZA);
            write(image, left, y + 3 * LINHA, "ORIGINAL (E PODE SER EDITADO).", CINZA);
        } else {
            write(image, left, Y_TITULO_COR, "COR: CLIQUE OU ARRASTE NAS BARRAS", DESTAQUE);
            drawSliders(image, left, state.color);
            write(image, left, Y_CORES - 11, "ATALHOS", CINZA);
        }
    }

    // ---- campos de texto: o campo em que se digita ganha moldura e um traço no fim
    if (fieldsVisible(state)) {
        std::vector<PanelField> campos = fields(state);
        for (int i = 0; i < (int)campos.size(); i++) {
            const PanelField& f = campos[i];
            bool foco = i == state.focusField;
            PixelFont::drawText(image, left + f.x0 - (int)f.label.size() * 6 - 3, f.y0 + 6, f.label,
                                CINZA, 1);
            fillRectangle(image, left + f.x0 - 1, f.y0 - 1, left + f.x1 + 1, f.y1 + 1,
                          foco ? DESTAQUE : BOTAO);
            fillRectangle(image, left + f.x0, f.y0, left + f.x1, f.y1, CAMPO);
            std::string texto = i < (int)state.fieldText.size() ? state.fieldText[i] : "";
            if (foco) {
                texto += "_";
            }
            // Se o texto não couber no campo, mostra só o fim dele (onde se digita).
            int cabem = (f.x1 - f.x0 - 6) / (PixelFont::GLYPH_WIDTH + 1);
            if ((int)texto.size() > cabem) {
                texto = texto.substr(texto.size() - cabem);
            }
            PixelFont::drawText(image, left + f.x0 + 4, f.y0 + 6, PixelFont::toPanelText(texto),
                                TEXTO, 1);
        }
    }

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

bool EditPanel::findField(const EditPanelState& state, int i, int& x, int& y) {
    if (!fieldsVisible(state)) {
        return false;
    }
    std::vector<PanelField> campos = fields(state);
    if (i < 0 || i >= (int)campos.size()) {
        return false;
    }
    x = (campos[i].x0 + campos[i].x1) / 2;
    y = (campos[i].y0 + campos[i].y1) / 2;
    return true;
}

bool EditPanel::hit(int x, int y, const EditPanelState& state, EditClick& click) {
    // Barras de cor: a faixa de cada barra (com 3 pixels de folga em cima e
    // embaixo, para ficar fácil de acertar).
    if (state.hasSelection && state.tab == EditTab::Color && x >= BARRA_X0 - 3 &&
        x < BARRA_X0 + BARRA_LARGURA + 3) {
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

    // Campos de texto da aba aberta.
    if (fieldsVisible(state)) {
        std::vector<PanelField> campos = fields(state);
        for (int i = 0; i < (int)campos.size(); i++) {
            if (x >= campos[i].x0 - 1 && x < campos[i].x1 + 1 && y >= campos[i].y0 - 1 &&
                y < campos[i].y1 + 1) {
                click.action = EditAction::FocusField;
                click.field = i;
                return true;
            }
        }
    }
    return false;
}
