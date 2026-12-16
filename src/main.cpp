#include "render/Renderer.h"
#include "render/ViewState.h"
#include "scene/CenarioArthur.h"
#include "scene/ObjExporter.h"
#include "scene/Scene.h"
#include "ui/Application.h"
#include "ui/Display.h"

#include <exception>
#include <iostream>
#include <string>

namespace {

void printUsage(const char* program) {
    std::cerr << "Uso:\n"
              << "  " << program << "                         abre a janela\n"
              << "  " << program << " render <saida.ppm> [modo] [tamanho]\n"
              << "      grava a imagem sem abrir janela. Modos: perspectiva (padrão),\n"
              << "      ortografica, cavaleira, cabinet, 1ponto, 2pontos, 3pontos, topo.\n"
              << "      tamanho: lado da imagem em pixels (padrão 500)\n"
              << "  " << program << " obj                      exporta o cenário para .obj\n";
}

int runRender(int argc, char* argv[]) {
    if (argc < 3 || argc > 5) {
        printUsage(argv[0]);
        return 2;
    }

    ViewMode mode = ViewMode::Perspective;
    if (argc >= 4 && !ViewState::parse(argv[3], mode)) {
        std::cerr << "Modo desconhecido: " << argv[3] << '\n';
        printUsage(argv[0]);
        return 2;
    }
    const int size = argc == 5 ? std::stoi(argv[4]) : 500;

    const Scene scene;
    ViewState view;
    view.setMode(mode);
    const Image image = Renderer::render(scene, view.camera(), size, size);
    if (!image.savePpm(argv[2])) {
        std::cerr << "Nao foi possivel gravar " << argv[2] << '\n';
        return 1;
    }
    std::cout << "Gerado: " << argv[2] << " (" << ViewState::name(mode) << ", " << size << "x"
              << size << ")\n";
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc >= 2 && std::string(argv[1]) == "render") {
            return runRender(argc, argv);
        }
        if (argc == 2 && std::string(argv[1]) == "obj") {
            const CenarioArthur scene;
            exportObj(scene, "cenario_exportado.obj");
            std::cout << "Cenario exportado para cenario_exportado.obj e cenario_exportado.mtl\n";
            return 0;
        }
        if (argc > 1) {
            printUsage(argv[0]);
            return 2;
        }

        Application application(500);
        // O quadro tem a cena (renderizada em 500 x 500) e, à direita, o painel de
        // edição. A janela abre maior e mostra esse quadro ampliado.
        Display display(application.frameWidth(), application.frameHeight(), "Vila do Chaves");
        display.run(application);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}
