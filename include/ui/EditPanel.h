#pragma once

#include "core/Color.h"
#include "core/Vector3.h"
#include "render/Renderer.h"

#include <string>
#include <vector>

// As abas do painel de edição: uma por transformação básica, mais a cor.
enum class EditTab {
    Move,    // translação: botões e coordenadas digitadas
    Rotate,  // rotação por quatérnio, em torno do centro do objeto
    Scale,   // escala
    Shear,   // cisalhamento
    Color    // pintura
};
constexpr int kEditTabCount = 5;

// O que um botão (ou uma tecla) do painel de edição pede.
enum class EditAction {
    None,
    Move,           // mover o objeto selecionado na direção "direction"
    MoveTo,         // mover o centro do objeto para as coordenadas digitadas
    RotateApply,    // girar pelo eixo e pelo ângulo digitados (quatérnio)
    RotateAxis,     // girar em torno do eixo "direction" (de -1 ou +1) pelo ângulo digitado
    ScaleApply,     // escalar pelos três fatores digitados
    ScaleUniform,   // escalar por igual em x, y e z pelo fator "factor"
    ShearApply,     // cisalhar pelos seis valores digitados
    SetTab,         // mostrar a aba "tab"
    FocusField,     // começar a digitar no campo "field" da aba atual
    SetStep,        // trocar o tamanho do passo do movimento
    ResetPosition,  // voltar o objeto para o lugar de origem
    SetColor,       // pintar o objeto com a cor "colorIndex" da paleta (atalho)
    SetChannel,     // mudar um canal (R, G ou B) da cor: "channel" recebe "value"
    ResetColor,     // voltar para o material original
    SelectWhole,    // editar o objeto inteiro (todas as peças do grupo)
    SelectPiece,    // editar só a peça clicada
    Deselect        // tirar a seleção
};

struct EditClick {
    EditAction action = EditAction::None;
    Vector3 direction;    // Move: (1, 0, 0), (-1, 0, 0), (0, 1, 0), ...
    float step = 0.0f;    // SetStep
    int colorIndex = -1;  // SetColor
    int channel = -1;     // SetChannel: 0 = R, 1 = G, 2 = B
    float value = 0.0f;   // SetChannel: o valor novo, de 0 a 1
    EditTab tab = EditTab::Move;  // SetTab
    int field = -1;       // FocusField: posição do campo na aba
    float factor = 1.0f;  // ScaleUniform
};

// Tudo o que o painel mostra. Quem preenche é a Application.
struct EditPanelState {
    bool hasSelection = false;
    std::string name;      // nome do objeto selecionado
    Vector3 point;         // ponto clicado (já acompanhando o objeto, se ele se moveu)
    Vector3 normal;        // normal no ponto clicado
    float distance = 0.0f; // t do raio do pick
    Vector3 offset;        // deslocamento total do objeto
    bool isMirror = false; // o objeto é o espelho de outro
    Color color;           // a cor das barras R, G, B (a escolhida ou a atual do objeto)
    bool hasOwnColor = false;    // o objeto foi pintado pela interface
    int colorIndex = -1;   // atalho da paleta igual à cor (-1 = nenhum)
    bool inheritsColor = false;  // espelho pintado com a cor do original
    float step = 0.5f;     // passo atual do movimento
    bool wholeObject = true;  // editando o objeto inteiro (true) ou só a peça (false)
    int groupSize = 1;        // quantas peças tem o objeto inteiro

    EditTab tab = EditTab::Move;           // a aba aberta
    std::vector<std::string> fieldText;    // o texto de cada campo da aba aberta
    int focusField = -1;                   // campo em que se está digitando (-1 = nenhum)
    std::string preview;                   // linha de apoio da aba (por exemplo, o quatérnio)
    bool hasTransform = false;             // o objeto já tem rotação, escala ou cisalhamento
};

// Painel de edição desenhado à direita da imagem renderizada (item 5: pick e
// interface gráfica). Mostra as informações do pick e tem botões para mover
// (translação) e pintar o objeto selecionado.
class EditPanel {
public:
    static const int WIDTH = 260;     // largura do painel, em pixels
    static const int COLOR_COUNT = 8; // cores da paleta

    // Quantos campos de texto tem a aba (Move: 3, Rotate: 4, Scale: 3, Shear: 6, Color: 0).
    static int fieldCount(EditTab tab);
    // Quantos caracteres cabem num campo.
    static const int FIELD_CHARS = 10;
    // Nome da aba, como aparece no painel.
    static const char* tabName(EditTab tab);

    // Cor i da paleta (0 a COLOR_COUNT - 1) e o nome dela.
    static Color paletteColor(int i);
    static const char* paletteName(int i);
    // Posição de uma cor na paleta, ou -1 se ela não estiver lá.
    static int paletteIndex(const Color& color);

    // Desenha o painel na imagem, a partir da coluna left.
    static void draw(Image& image, int left, const EditPanelState& state);

    // (x, y) em pixels dentro do painel (x = 0 é a borda esquerda dele).
    // Se cair num botão, preenche click e devolve true.
    static bool hit(int x, int y, const EditPanelState& state, EditClick& click);

    // Centro (x, y), dentro do painel, do botão com esse texto (as cores da
    // paleta usam o nome: "VERMELHO", ...). Devolve false se não houver.
    static bool findButton(const EditPanelState& state, const std::string& label, int& x, int& y);

    // Barras de cor (R, G, B). sliderValue: o valor (0 a 1) da coluna x do
    // painel, limitado às pontas da barra (usado ao arrastar o mouse).
    // sliderPoint: o ponto (x, y) do painel que corresponde ao valor value na
    // barra do canal channel.
    static float sliderValue(int x);
    static void sliderPoint(int channel, float value, int& x, int& y);
};
