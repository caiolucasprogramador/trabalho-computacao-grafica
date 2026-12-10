#include "ui/Display.h"

#include <GLFW/glfw3.h>

#include <stdexcept>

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

void Display::run() {
    while (glfwWindowShouldClose(window_) == GLFW_FALSE) {
        int framebufferWidth = 0;
        int framebufferHeight = 0;
        glfwGetFramebufferSize(window_, &framebufferWidth, &framebufferHeight);
        glViewport(0, 0, framebufferWidth, framebufferHeight);

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glfwSwapBuffers(window_);
        glfwPollEvents();
    }
}
