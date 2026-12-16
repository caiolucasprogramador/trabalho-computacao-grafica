#pragma once

#include "core/Color.h"
#include "core/Vector3.h"
#include "lights/LightKind.h"
#include "render/Renderer.h"

#include <string>
#include <vector>

// As abas do painel de edição.
// As seis primeiras são do objeto selecionado (precisam de um pick); as três
// últimas são páginas que funcionam sempre: câmera, luzes e ajuda.
enum class EditTab {
    Move,    // translação: botões e coordenadas digitadas
    Rotate,  // rotação por quatérnio, em torno de um ponto (o centro ou um digitado)
    Scale,   // escala, em torno de um ponto
    Shear,   // cisalhamento, em torno de um ponto
    Mirror,  // espelho: plano por um ponto e uma normal (o próprio objeto ou uma cópia)
    Color,   // pintura
    Camera,  // Eye, At, Up, d e janela digitados
    Light,   // todas as luzes: intensidade, posição, direção e abertura do spot
    Help     // teclas e mouse
};
constexpr int kEditTabCount = 9;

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
    PivotCenter,    // o ponto fixo (do giro, da escala, do cisalhamento) volta a ser o centro
    PivotPick,      // o ponto fixo passa a ser o ponto clicado no objeto
    MirrorPlanePick,  // o plano do espelho passa pelo ponto clicado, com a normal de lá
    MirrorSelf,     // espelhar o próprio objeto (ele passa para o outro lado do plano)
    MirrorCopy,     // criar uma cópia espelhada (o original fica onde está)
    SetTab,         // mostrar a aba "tab"
    FocusField,     // começar a digitar no campo "field" da aba atual
    SetStep,        // trocar o tamanho do passo do movimento
    ResetPosition,  // voltar o objeto para o lugar de origem
    SetColor,       // pintar o objeto com a cor "colorIndex" da paleta (atalho)
    SetChannel,     // mudar um canal (R, G ou B) da cor: "channel" recebe "value"
    ResetColor,     // voltar para o material original
    SelectWhole,    // editar o objeto inteiro (todas as peças do grupo)
    SelectPiece,    // editar só a peça clicada
    Deselect,       // tirar a seleção
    CameraApply,    // aplicar Eye, At, Up, d e a janela digitados
    SelectLight,    // escolher a luz "light" na aba LUZES
    LightApply,     // aplicar os campos na luz escolhida
    LightsReset     // todas as luzes voltam aos valores do começo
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
    int light = -1;       // SelectLight
};

// Tudo o que o painel mostra. Quem preenche é a Application.
struct EditPanelState {
    bool hasSelection = false;
    std::string name;      // nome do objeto selecionado
    Vector3 point;         // ponto clicado (já acompanhando o objeto, se ele se moveu)
    Vector3 normal;        // normal no ponto clicado
    float distance = 0.0f; // t do raio do pick
    float eyeDistance = 0.0f;  // |ponto - Eye|: distância de agora do olho até o ponto
    Vector3 offset;        // deslocamento total do objeto
    bool isMirror = false; // o objeto é o espelho de outro
    bool isCopy = false;   // o objeto é uma cópia espelhada criada pela interface
    Color color;           // a cor das barras R, G, B (a escolhida ou a atual do objeto)
    bool hasOwnColor = false;    // o objeto foi pintado pela interface
    int colorIndex = -1;   // atalho da paleta igual à cor (-1 = nenhum)
    bool inheritsColor = false;  // espelho pintado com a cor do original
    float step = 0.5f;     // passo atual do movimento
    bool wholeObject = true;  // editando o objeto inteiro (true) ou só a peça (false)
    int groupSize = 1;        // quantas peças tem o objeto inteiro

    EditTab tab = EditTab::Move;           // a aba aberta
    EditTab objectTab = EditTab::Move;     // a última aba do objeto (para o botão OBJETO)
    std::vector<std::string> fieldText;    // o texto de cada campo da aba aberta
    int focusField = -1;                   // campo em que se está digitando (-1 = nenhum)
    std::string preview;                   // linha de apoio da aba (por exemplo, o quatérnio)
    bool hasTransform = false;             // o objeto já tem rotação, escala ou cisalhamento

    // Aba CÂMERA: a base da câmera (u, v, w), o nome da projeção e o zoom.
    Vector3 cameraU;
    Vector3 cameraV;
    Vector3 cameraW;
    std::string projectionName;
    float zoom = 1.0f;

    // Aba LUZES.
    std::vector<std::string> lightShortNames;  // um botão por luz
    int light = -1;                            // a luz escolhida (-1 = nenhuma)
    std::string lightName;
    std::string lightAbout;                    // o que a luz é no cenário
    LightKind lightKind = LightKind::Ambient;
};

// Painel de edição desenhado à direita da imagem renderizada (item 5: pick e
// interface gráfica). Em cima ficam as páginas OBJETO, CÂMERA, LUZES e AJUDA.
// Na página OBJETO aparecem as informações do pick e as abas para mover, girar,
// escalar, cisalhar, espelhar e pintar o objeto selecionado.
class EditPanel {
public:
    static const int WIDTH = 260;     // largura do painel, em pixels
    static const int COLOR_COUNT = 8; // cores da paleta

    // Quantos campos de texto tem a aba (Move: 3, Rotate: 7, Scale: 6, Shear: 9,
    // Mirror: 6, Color: 0, Camera: 14, Help: 0). Na aba Light depende do tipo da
    // luz (ambiente: 3, direcional e pontual: 6, spot: 11).
    static int fieldCount(EditTab tab, LightKind kind = LightKind::Spot);
    // Posição do primeiro dos três campos do "ponto fixo" (o ponto em torno do qual
    // se gira, escala, cisalha ou por onde passa o plano do espelho), ou -1 se a aba
    // não tiver ponto fixo. Campos vazios = o centro do objeto.
    static int pivotField(EditTab tab);
    // true para as abas do objeto selecionado (Move a Color).
    static bool isObjectTab(EditTab tab);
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
    // Se cair num botão ou num campo, preenche click e devolve true.
    static bool hit(int x, int y, const EditPanelState& state, EditClick& click);

    // Centro (x, y), dentro do painel, do botão com esse texto (as cores da
    // paleta usam o nome: "VERMELHO", ...). Devolve false se não houver.
    static bool findButton(const EditPanelState& state, const std::string& label, int& x, int& y);
    // Centro (x, y), dentro do painel, do campo i da aba aberta. false se não houver.
    static bool findField(const EditPanelState& state, int i, int& x, int& y);

    // Barras de cor (R, G, B). sliderValue: o valor (0 a 1) da coluna x do
    // painel, limitado às pontas da barra (usado ao arrastar o mouse).
    // sliderPoint: o ponto (x, y) do painel que corresponde ao valor value na
    // barra do canal channel.
    static float sliderValue(int x);
    static void sliderPoint(int channel, float value, int& x, int& y);
};
