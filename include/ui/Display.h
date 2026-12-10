#pragma once

struct GLFWwindow;

class Display {
public:
    Display(int width, int height, const char* title);
    ~Display();

    Display(const Display&) = delete;
    Display& operator=(const Display&) = delete;

    void run();

private:
    GLFWwindow* window_ = nullptr;
};
