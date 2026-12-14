#pragma once

#include "render/Renderer.h"
#include "render/ViewState.h"

// O que um clique no painel pede.
struct PanelClick {
    enum class Kind { SetMode, ZoomIn, ZoomOut } kind = Kind::SetMode;
    ViewMode mode = ViewMode::Perspective;  // vale quando kind == SetMode
};

// Painel de botões desenhado direto na imagem renderizada (item 5.2: interface gráfica).
// Uma faixa no topo, com um botão por modo de visualização e os botões de zoom.
// Não depende de janela nem de bibliotecas: usa uma fonte 3x5 embutida.
class ControlPanel {
public:
    static constexpr int kHeight = 26;  // altura da faixa, em pixels
    static constexpr int kButtonCount = 10;

    // Desenha a faixa sobre o topo da imagem. O botão do modo ativo fica destacado.
    static void draw(Image& image, ViewMode activeMode);

    // Se (px, py) cair sobre um botão, preenche click e devolve true.
    static bool hit(int px, int py, int imageWidth, PanelClick& click);

    // O pedido do botão i (os oito primeiros são os modos, na ordem das teclas 1 a 8).
    static PanelClick buttonClick(int index);

    // Rótulo do botão i (0 a kButtonCount - 1), em maiúsculas.
    static const char* label(int index);
};
