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

    // Tecla de comando apertada: '1' a '8' (modos), '+' (zoom in) ou '-' (zoom out).
    virtual void onKey(char key) = 0;

    // Clique com o botão esquerdo, na posição do mouse em coordenadas da janela.
    virtual void onClick(double mouseX, double mouseY, int windowWidth, int windowHeight) = 0;

    // Texto da barra de título.
    virtual std::string title() const = 0;
};
