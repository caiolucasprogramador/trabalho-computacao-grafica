#include "ui/Display.h"

#include "ui/Picker.h"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <stdexcept>
#include <string>

Display::Display(int width, int height, const char* title) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("Display: largura e altura devem ser positivas");
    }

    if (glfwInit() != GLFW_TRUE) {
        throw std::runtime_error("Display: nao foi possivel inicializar o GLFW");
    }

    // A imagem continua com width x height pixels (a cena é renderizada em
    // 500 x 500); a janela só a MOSTRA maior: o run() estica cada pixel para
    // caber na janela, sem deformar. O tamanho fica no meio do caminho entre o
    // tamanho da imagem (escala 1) e o maior que cabe na área livre da tela (sem a
    // barra de tarefas), com a mesma proporção.
    float escala = 1.0f;
    int areaX = 0;
    int areaY = 0;
    int areaLargura = 0;
    int areaAltura = 0;
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    if (monitor != nullptr) {
        glfwGetMonitorWorkarea(monitor, &areaX, &areaY, &areaLargura, &areaAltura);
        // Deixa uma folga para a barra de título e as bordas da janela.
        const float escalaX = 0.95f * static_cast<float>(areaLargura) / static_cast<float>(width);
        const float escalaY = 0.88f * static_cast<float>(areaAltura) / static_cast<float>(height);
        float escalaMaxima = escalaX < escalaY ? escalaX : escalaY;
        if (escalaMaxima < 1.0f) {
            escalaMaxima = 1.0f;  // nunca menor que o tamanho da imagem
        }
        // Média entre 1 (o tamanho antigo) e a maior que cabe.
        escala = (1.0f + escalaMaxima) / 2.0f;
    }
    const int larguraJanela = static_cast<int>(width * escala);
    const int alturaJanela = static_cast<int>(height * escala);

    // A janela pode ser redimensionada, mas sempre com a proporção da imagem.
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);  // só aparece depois de centralizada
    window_ = glfwCreateWindow(larguraJanela, alturaJanela, title, nullptr, nullptr);
    if (window_ == nullptr) {
        glfwTerminate();
        throw std::runtime_error("Display: nao foi possivel criar a janela");
    }
    glfwSetWindowAspectRatio(window_, width, height);
    glfwSetWindowSizeLimits(window_, width / 2, height / 2, GLFW_DONT_CARE, GLFW_DONT_CARE);

    // Centraliza a janela na área livre da tela (contando a barra de título).
    if (monitor != nullptr) {
        int bordaEsquerda = 0;
        int bordaTopo = 0;
        int bordaDireita = 0;
        int bordaBaixo = 0;
        glfwGetWindowFrameSize(window_, &bordaEsquerda, &bordaTopo, &bordaDireita, &bordaBaixo);
        const int x = areaX + (areaLargura - larguraJanela) / 2;
        const int y = areaY + bordaTopo + (areaAltura - bordaTopo - alturaJanela) / 2;
        glfwSetWindowPos(window_, x, y);
    }
    glfwShowWindow(window_);

    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);
    glfwSetWindowUserPointer(window_, this);
    glfwSetScrollCallback(window_, &Display::onScrollEvent);
    glfwSetCharCallback(window_, &Display::onCharEvent);
}

void Display::onCharEvent(GLFWwindow* window, unsigned int codepoint) {
    Display* display = static_cast<Display*>(glfwGetWindowUserPointer(window));
    // Só os caracteres ASCII imprimíveis interessam (dígitos, '.', ',', '-').
    if (display != nullptr && codepoint >= 32 && codepoint < 127) {
        display->typed_ += static_cast<char>(codepoint);
    }
}

void Display::onScrollEvent(GLFWwindow* window, double /*xoffset*/, double yoffset) {
    Display* display = static_cast<Display*>(glfwGetWindowUserPointer(window));
    if (display != nullptr) {
        display->scrollY_ += yoffset;
    }
}

Display::~Display() {
    if (window_ != nullptr) {
        glfwDestroyWindow(window_);
        glfwTerminate();
    }
}

void Display::toggleFullscreen() {
    if (!fullscreen_) {
        glfwGetWindowPos(window_, &windowedX_, &windowedY_);
        glfwGetWindowSize(window_, &windowedWidth_, &windowedHeight_);
        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* mode = monitor != nullptr ? glfwGetVideoMode(monitor) : nullptr;
        if (mode == nullptr) {
            return;  // sem monitor para ocupar
        }
        glfwSetWindowMonitor(window_, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
        fullscreen_ = true;
    } else {
        glfwSetWindowMonitor(window_, nullptr, windowedX_, windowedY_, windowedWidth_,
                             windowedHeight_, 0);
        fullscreen_ = false;
    }
    glfwSwapInterval(1);
}

void Display::mouseInImage(double mouseX, double mouseY, double& x, double& y, int& width,
                           int& height) const {
    int windowWidth = 0;
    int windowHeight = 0;
    glfwGetWindowSize(window_, &windowWidth, &windowHeight);
    x = mouseX;
    y = mouseY;
    width = windowWidth;
    height = windowHeight;
    if (imageWidth_ <= 0 || imageHeight_ <= 0 || windowWidth <= 0 || windowHeight <= 0) {
        return;
    }
    mouseInDrawnImage(mouseX, mouseY, windowWidth, windowHeight, imageWidth_, imageHeight_, x, y,
                      width, height);
}

bool Display::keyPressedNow(int key) {
    const bool down = glfwGetKey(window_, key) == GLFW_PRESS;
    const bool pressedNow = down && !keyWasDown_[key];
    keyWasDown_[key] = down;
    return pressedNow;
}

void Display::run(DisplayListener& listener) {
    struct CommandKey {
        int key;
        char command;
    };
    static const CommandKey commandKeys[] = {
        {GLFW_KEY_1, '1'}, {GLFW_KEY_2, '2'}, {GLFW_KEY_3, '3'}, {GLFW_KEY_4, '4'},
        {GLFW_KEY_5, '5'}, {GLFW_KEY_6, '6'}, {GLFW_KEY_7, '7'}, {GLFW_KEY_8, '8'},
        {GLFW_KEY_0, '0'}, {GLFW_KEY_KP_0, '0'},  // vista inicial
        {GLFW_KEY_P, 'p'},                        // salva a imagem
        {GLFW_KEY_R, 'r'},                        // reseta a cena
        {GLFW_KEY_EQUAL, '+'}, {GLFW_KEY_KP_ADD, '+'},
        {GLFW_KEY_MINUS, '-'}, {GLFW_KEY_KP_SUBTRACT, '-'},
        // Mover o objeto selecionado: minúscula = sentido negativo, maiúscula = positivo.
        {GLFW_KEY_PAGE_DOWN, 'y'}, {GLFW_KEY_PAGE_UP, 'Y'},
    };
    // As setas giram a vista; com Shift, movem o objeto.
    static const CommandKey arrowKeys[] = {
        {GLFW_KEY_LEFT, 'x'}, {GLFW_KEY_RIGHT, 'X'}, {GLFW_KEY_UP, 'z'}, {GLFW_KEY_DOWN, 'Z'},
    };
    // Teclas de edição de texto, e o que elas mandam ao listener quando um campo está aberto.
    static const CommandKey editKeys[] = {
        {GLFW_KEY_BACKSPACE, '\b'}, {GLFW_KEY_ENTER, '\n'}, {GLFW_KEY_KP_ENTER, '\n'},
        {GLFW_KEY_TAB, '\t'}, {GLFW_KEY_ESCAPE, 27},
    };

    double previousTime = glfwGetTime();
    std::string shownTitle;

    while (glfwWindowShouldClose(window_) == GLFW_FALSE) {
        const double now = glfwGetTime();
        const float seconds = static_cast<float>(now - previousTime);
        previousTime = now;

        const bool typing = listener.wantsText();
        const bool shift = glfwGetKey(window_, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                           glfwGetKey(window_, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;

        // Esc, Backspace, Enter e Tab: com um campo aberto são texto; senão, Esc fecha.
        for (const CommandKey& command : editKeys) {
            if (!keyPressedNow(command.key)) {
                continue;
            }
            if (typing) {
                listener.onKey(command.command);
            } else if (command.key == GLFW_KEY_ESCAPE) {
                glfwSetWindowShouldClose(window_, GLFW_TRUE);
            }
        }

        // Tela cheia: F11 sempre; F só quando não se está digitando.
        if (keyPressedNow(GLFW_KEY_F11)) {
            toggleFullscreen();
        }
        const bool fPressed = keyPressedNow(GLFW_KEY_F);
        if (fPressed && !typing) {
            toggleFullscreen();
        }

        if (typing) {
            // Digitando: as teclas de comando só atualizam o estado (para não disparar
            // quando o campo fechar) e o que foi digitado vai como texto.
            for (const CommandKey& command : commandKeys) {
                keyPressedNow(command.key);
            }
            for (const CommandKey& command : arrowKeys) {
                keyPressedNow(command.key);
            }
            for (char c : typed_) {
                listener.onKey(c);
            }
        } else {
            for (const CommandKey& command : commandKeys) {
                if (keyPressedNow(command.key)) {
                    listener.onKey(command.command);
                }
            }
            for (const CommandKey& command : arrowKeys) {
                // Com Shift a seta move o objeto (um passo por aperto); sem Shift ela
                // gira a vista enquanto estiver apertada (ver MoveInput abaixo).
                if (keyPressedNow(command.key) && shift) {
                    listener.onKey(command.command);
                }
            }
        }
        typed_.clear();

        // Clique: só no instante em que o botão é apertado.
        const bool mouseDown = glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        if (mouseDown && !mouseWasDown_) {
            double mouseX = 0.0;
            double mouseY = 0.0;
            int windowWidth = 0;
            int windowHeight = 0;
            glfwGetCursorPos(window_, &mouseX, &mouseY);
            double imageX = 0.0;
            double imageY = 0.0;
            mouseInImage(mouseX, mouseY, imageX, imageY, windowWidth, windowHeight);
            listener.onClick(imageX, imageY, windowWidth, windowHeight);
            lastMouseX_ = mouseX;
            lastMouseY_ = mouseY;
        } else if (mouseDown) {
            // Botão continua apertado: se o mouse andou, é um arrasto.
            double mouseX = 0.0;
            double mouseY = 0.0;
            glfwGetCursorPos(window_, &mouseX, &mouseY);
            if (mouseX != lastMouseX_ || mouseY != lastMouseY_) {
                int windowWidth = 0;
                int windowHeight = 0;
                double imageX = 0.0;
                double imageY = 0.0;
                mouseInImage(mouseX, mouseY, imageX, imageY, windowWidth, windowHeight);
                listener.onDrag(imageX, imageY, windowWidth, windowHeight);
                lastMouseX_ = mouseX;
                lastMouseY_ = mouseY;
            }
        }
        mouseWasDown_ = mouseDown;

        // Botão direito apertado: arrastar gira a vista.
        const bool rightDown =
            glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
        double cursorX = 0.0;
        double cursorY = 0.0;
        glfwGetCursorPos(window_, &cursorX, &cursorY);
        if (rightDown && rightWasDown_ && (cursorX != lastRightX_ || cursorY != lastRightY_)) {
            listener.onLook(cursorX - lastRightX_, cursorY - lastRightY_);
        }
        rightWasDown_ = rightDown;
        lastRightX_ = cursorX;
        lastRightY_ = cursorY;

        // Roda do mouse: soma o que girou desde o último quadro.
        if (scrollY_ != 0.0) {
            listener.onScroll(scrollY_);
            scrollY_ = 0.0;
        }

        // Sem botão apertado, o mouse só passeia: serve para destacar botões.
        if (!mouseDown && !rightDown) {
            int windowWidth = 0;
            int windowHeight = 0;
            double imageX = 0.0;
            double imageY = 0.0;
            mouseInImage(cursorX, cursorY, imageX, imageY, windowWidth, windowHeight);
            listener.onHover(imageX, imageY, windowWidth, windowHeight);
        }

        MoveInput input;
        input.forward = glfwGetKey(window_, GLFW_KEY_W) == GLFW_PRESS;
        input.backward = glfwGetKey(window_, GLFW_KEY_S) == GLFW_PRESS;
        input.left = glfwGetKey(window_, GLFW_KEY_A) == GLFW_PRESS;
        input.right = glfwGetKey(window_, GLFW_KEY_D) == GLFW_PRESS;
        input.up = glfwGetKey(window_, GLFW_KEY_Q) == GLFW_PRESS;
        input.down = glfwGetKey(window_, GLFW_KEY_E) == GLFW_PRESS;
        if (!shift) {
            input.turnLeft = glfwGetKey(window_, GLFW_KEY_LEFT) == GLFW_PRESS;
            input.turnRight = glfwGetKey(window_, GLFW_KEY_RIGHT) == GLFW_PRESS;
            input.turnUp = glfwGetKey(window_, GLFW_KEY_UP) == GLFW_PRESS;
            input.turnDown = glfwGetKey(window_, GLFW_KEY_DOWN) == GLFW_PRESS;
        }

        const Image& image = listener.frame(input, seconds);

        const std::string title = listener.title();
        if (title != shownTitle) {
            glfwSetWindowTitle(window_, title.c_str());
            shownTitle = title;
        }

        // A tela pode ter mais pixels que a janela (escala de 150%, por exemplo).
        int framebufferWidth = 0;
        int framebufferHeight = 0;
        glfwGetFramebufferSize(window_, &framebufferWidth, &framebufferHeight);
        glViewport(0, 0, framebufferWidth, framebufferHeight);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // A imagem ocupa a maior área que cabe sem esticar, centralizada; o que sobra
        // (em tela cheia, numa tela larga) fica preto.
        imageWidth_ = image.width;
        imageHeight_ = image.height;
        const float scale = std::min(static_cast<float>(framebufferWidth) / image.width,
                                     static_cast<float>(framebufferHeight) / image.height);
        const int drawnWidth = static_cast<int>(image.width * scale + 0.5f);
        const int drawnHeight = static_cast<int>(image.height * scale + 0.5f);
        glViewport((framebufferWidth - drawnWidth) / 2, (framebufferHeight - drawnHeight) / 2,
                   drawnWidth, drawnHeight);

        // O pixel (0, 0) da imagem é o canto superior esquerdo: começa no topo e desce.
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glRasterPos2f(-1.0f, 1.0f);
        glPixelZoom(static_cast<float>(drawnWidth) / static_cast<float>(image.width),
                    -static_cast<float>(drawnHeight) / static_cast<float>(image.height));
        glDrawPixels(image.width, image.height, GL_RGB, GL_UNSIGNED_BYTE, image.pixels.data());

        glfwSwapBuffers(window_);
        glfwPollEvents();
    }
}
