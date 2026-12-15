#include "ui/Display.h"

#include <GLFW/glfw3.h>

#include <stdexcept>
#include <string>

Display::Display(int width, int height, const char* title) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("Display: largura e altura devem ser positivas");
    }

    if (glfwInit() != GLFW_TRUE) {
        throw std::runtime_error("Display: nao foi possivel inicializar o GLFW");
    }

    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    window_ = glfwCreateWindow(width, height, title, nullptr, nullptr);
    if (window_ == nullptr) {
        glfwTerminate();
        throw std::runtime_error("Display: nao foi possivel criar a janela");
    }

    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);
}

Display::~Display() {
    if (window_ != nullptr) {
        glfwDestroyWindow(window_);
        glfwTerminate();
    }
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
        {GLFW_KEY_EQUAL, '+'}, {GLFW_KEY_KP_ADD, '+'},
        {GLFW_KEY_MINUS, '-'}, {GLFW_KEY_KP_SUBTRACT, '-'},
        // Mover o objeto selecionado: minúscula = sentido negativo, maiúscula = positivo.
        {GLFW_KEY_LEFT, 'x'}, {GLFW_KEY_RIGHT, 'X'},
        {GLFW_KEY_PAGE_DOWN, 'y'}, {GLFW_KEY_PAGE_UP, 'Y'},
        {GLFW_KEY_UP, 'z'}, {GLFW_KEY_DOWN, 'Z'},
    };

    double previousTime = glfwGetTime();
    std::string shownTitle;

    while (glfwWindowShouldClose(window_) == GLFW_FALSE) {
        const double now = glfwGetTime();
        const float seconds = static_cast<float>(now - previousTime);
        previousTime = now;

        if (glfwGetKey(window_, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window_, GLFW_TRUE);
        }

        for (const CommandKey& command : commandKeys) {
            if (keyPressedNow(command.key)) {
                listener.onKey(command.command);
            }
        }

        // Clique: só no instante em que o botão é apertado.
        const bool mouseDown = glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        if (mouseDown && !mouseWasDown_) {
            double mouseX = 0.0;
            double mouseY = 0.0;
            int windowWidth = 0;
            int windowHeight = 0;
            glfwGetCursorPos(window_, &mouseX, &mouseY);
            glfwGetWindowSize(window_, &windowWidth, &windowHeight);
            listener.onClick(mouseX, mouseY, windowWidth, windowHeight);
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
                glfwGetWindowSize(window_, &windowWidth, &windowHeight);
                listener.onDrag(mouseX, mouseY, windowWidth, windowHeight);
                lastMouseX_ = mouseX;
                lastMouseY_ = mouseY;
            }
        }
        mouseWasDown_ = mouseDown;

        MoveInput input;
        input.forward = glfwGetKey(window_, GLFW_KEY_W) == GLFW_PRESS;
        input.backward = glfwGetKey(window_, GLFW_KEY_S) == GLFW_PRESS;
        input.left = glfwGetKey(window_, GLFW_KEY_A) == GLFW_PRESS;
        input.right = glfwGetKey(window_, GLFW_KEY_D) == GLFW_PRESS;
        input.up = glfwGetKey(window_, GLFW_KEY_Q) == GLFW_PRESS;
        input.down = glfwGetKey(window_, GLFW_KEY_E) == GLFW_PRESS;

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

        // O pixel (0, 0) da imagem é o canto superior esquerdo: começa no topo e desce.
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glRasterPos2f(-1.0f, 1.0f);
        glPixelZoom(static_cast<float>(framebufferWidth) / static_cast<float>(image.width),
                    -static_cast<float>(framebufferHeight) / static_cast<float>(image.height));
        glDrawPixels(image.width, image.height, GL_RGB, GL_UNSIGNED_BYTE, image.pixels.data());

        glfwSwapBuffers(window_);
        glfwPollEvents();
    }
}
