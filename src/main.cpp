#include "ui/Display.h"
#include "scene/CenarioArthur.h"
#include "scene/ObjExporter.h"

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    try {
        if (argc == 2 && std::string(argv[1]) == "obj") {
            const CenarioArthur scene;
            exportObj(scene, "cenario_exportado.obj");
            std::cout << "Cenario exportado para cenario_exportado.obj e cenario_exportado.mtl\n";
            return 0;
        }
        if (argc > 1) {
            std::cerr << "Uso: " << argv[0] << " [obj]\n";
            return 2;
        }

        Display display(500, 500, "Vila do Chaves");
        display.run();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}
