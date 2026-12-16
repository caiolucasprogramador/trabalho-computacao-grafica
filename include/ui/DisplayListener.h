#pragma once

#include "render/Renderer.h"
#include "ui/ObserverController.h"

#include <string>

// O que a janela precisa de quem a usa. Fica separado da Display para que a lógica
// da aplicação não dependa de GLFW (e possa ser testada sem abrir janela).
class DisplayListener {
public:
    virtual ~DisplayListener() = default;

    // Chamado a cada quadro: devolve a imagem a mostrar. input diz quais teclas de
    // movimento estão pressionadas e seconds é o tempo desde o quadro anterior.
    virtual const Image& frame(const MoveInput& input, float seconds) = 0;

    // Tecla de comando apertada: '1' a '8' (modos), '0' (vista inicial), 'p' (salvar imagem), 'r' (resetar a cena), '+' (zoom in),
    // '-' (zoom out), ou
    // mover o objeto selecionado: 'x'/'X' (x- e x+), 'y'/'Y' (y- e y+), 'z'/'Z' (z- e z+).
    virtual void onKey(char key) = 0;

    // Clique com o botão esquerdo, na posição do mouse em coordenadas da janela.
    virtual void onClick(double mouseX, double mouseY, int windowWidth, int windowHeight) = 0;

    // O mouse se moveu com o botão esquerdo apertado (arrastar), depois de um onClick.
    // Quem não precisa não faz nada (por isso já vem com o corpo vazio).
    virtual void onDrag(double /*mouseX*/, double /*mouseY*/, int /*windowWidth*/,
                        int /*windowHeight*/) {}

    // O mouse se moveu com o botão direito apertado: dx e dy em pixels da janela
    // (dx > 0 = para a direita, dy > 0 = para baixo). Serve para girar a vista.
    virtual void onLook(double /*dx*/, double /*dy*/) {}

    // Roda do mouse: positivo = para frente (aproxima), negativo = para trás (afasta).
    virtual void onScroll(double /*amount*/) {}

    // O mouse está parado ou andando sem botão apertado, na posição dada.
    virtual void onHover(double /*mouseX*/, double /*mouseY*/, int /*windowWidth*/,
                         int /*windowHeight*/) {}

    // Verdadeiro enquanto a aplicação está recebendo texto digitado (um campo do painel
    // está em edição). Aí a janela manda as teclas (dígitos, '.', '-', Backspace,
    // Enter, Tab e Esc) como texto, em vez de comandos, e Esc não fecha a janela:
    // chega como onKey(27). Backspace = '\b', Enter = '\n', Tab = '\t'.
    virtual bool wantsText() const { return false; }

    // Texto da barra de título.
    virtual std::string title() const = 0;
};
