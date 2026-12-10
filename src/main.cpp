#include "ui/Display.h"

#include <exception>
#include <iostream>

int main() {
    try {
        Display display(500, 500, "Vila do Chaves");
        display.run();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}
