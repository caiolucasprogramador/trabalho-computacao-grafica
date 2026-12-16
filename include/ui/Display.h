#pragma once

#include "ui/DisplayListener.h"

#include <string>

struct GLFWwindow;

// Janela GLFW que mostra a imagem do ray casting.
//
// Controles: W A S D andam, Q sobe, E desce; as setas (ou o botão direito apertado e
// arrastar) giram a vista; teclas 1 a 8 trocam o modo de visualização; + e - (ou a
// roda do mouse) fazem zoom; 0 volta à vista inicial; P salva a imagem; clique
// esquerdo seleciona um objeto (pick) ou aperta um botão de um painel. Com Shift, as
// setas movem o objeto selecionado em x (esquerda e direita) e em z (cima e baixo);
// Page Up e Page Down movem em y. Num campo de texto do painel as teclas viram texto
// digitado. F ou F11 alternam tela cheia (a imagem cresce mantendo a proporção, com
// faixas pretas nas sobras). Esc fecha (ou cancela a digitação).
//
// A imagem é desenhada com glDrawPixels (OpenGL clássico), que precisa de um
// contexto de compatibilidade (o padrão do GLFW no Linux e no Windows).
class Display {
public:
    // width x height = tamanho da imagem que será mostrada. A janela abre maior
    // (o maior tamanho que cabe na tela, com a mesma proporção) e a imagem é
    // ampliada para preenchê-la: a resolução da imagem não muda.
    Display(int width, int height, const char* title);
    ~Display();

    Display(const Display&) = delete;
    Display& operator=(const Display&) = delete;

    // Roda até a janela ser fechada, pedindo os quadros ao listener.
    void run(DisplayListener& listener);

private:
    // Verdadeiro uma vez só a cada vez que a tecla passa de solta para pressionada.
    bool keyPressedNow(int key);

    // Liga ou desliga a tela cheia.
    void toggleFullscreen();
    // Converte a posição do mouse (coordenadas da janela) para a posição dentro da
    // imagem desenhada, que em tela cheia fica centralizada e sem esticar. Devolve
    // o mouse e o tamanho como se a imagem ocupasse a "janela" inteira.
    void mouseInImage(double mouseX, double mouseY, double& x, double& y, int& width,
                      int& height) const;

    static void onScrollEvent(GLFWwindow* window, double xoffset, double yoffset);
    static void onCharEvent(GLFWwindow* window, unsigned int codepoint);

    GLFWwindow* window_ = nullptr;
    bool fullscreen_ = false;
    int windowedX_ = 100;  // posição e tamanho da janela antes da tela cheia
    int windowedY_ = 100;
    int windowedWidth_ = 0;
    int windowedHeight_ = 0;
    int imageWidth_ = 0;   // tamanho da última imagem mostrada (0 = ainda nenhuma)
    int imageHeight_ = 0;
    std::string typed_;     // caracteres digitados desde o último quadro
    double scrollY_ = 0.0;  // quanto a roda girou desde o último quadro
    bool rightWasDown_ = false;
    double lastRightX_ = 0.0;
    double lastRightY_ = 0.0;
    bool keyWasDown_[512] = {};
    bool mouseWasDown_ = false;
    double lastMouseX_ = 0.0;  // última posição do mouse, para saber se ele andou
    double lastMouseY_ = 0.0;
};
