#pragma once

#include "ui/DisplayListener.h"

struct GLFWwindow;

// Janela GLFW que mostra a imagem do ray casting.
//
// Controles: W A S D andam, Q sobe, E desce; teclas 1 a 8 trocam o modo de
// visualização; + e - fazem zoom; clique esquerdo seleciona um objeto (pick) ou
// aperta um botão do painel; Esc fecha.
//
// A imagem é desenhada com glDrawPixels (OpenGL clássico), que precisa de um
// contexto de compatibilidade (o padrão do GLFW no Linux e no Windows).
class Display {
public:
    Display(int width, int height, const char* title);
    ~Display();

    Display(const Display&) = delete;
    Display& operator=(const Display&) = delete;

    // Roda até a janela ser fechada, pedindo os quadros ao listener.
    void run(DisplayListener& listener);

private:
    // Verdadeiro uma vez só a cada vez que a tecla passa de solta para pressionada.
    bool keyPressedNow(int key);

    GLFWwindow* window_ = nullptr;
    bool keyWasDown_[512] = {};
    bool mouseWasDown_ = false;
};
