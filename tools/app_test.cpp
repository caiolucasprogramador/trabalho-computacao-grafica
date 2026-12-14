// Teste sem janela da parte interativa: movimento do observador, painel de botões,
// teclas de comando e pick. Usa a Application exatamente como a janela usaria.
// Compilar e rodar, a partir da raiz do projeto (sem Display.cpp nem main.cpp):
//   g++ -std=c++17 -O2 -pthread -Iinclude tools/app_test.cpp $(ls src/*/*.cpp | grep -v ui/Display.cpp) -o app_test
//   ./app_test [pasta_para_as_imagens]
#include <cmath>
#include <iostream>
#include <string>

#include "ui/Application.h"

namespace {

int failures = 0;

void check(bool condition, const std::string& what) {
    std::cout << (condition ? "  OK     " : "  FALHOU ") << what << '\n';
    if (!condition) {
        ++failures;
    }
}

bool near(float a, float b, float tolerance = 1e-3f) {
    return std::fabs(a - b) <= tolerance;
}

Camera levelCamera() {
    // Olhando para -z, na altura 5, sem inclinação.
    return Camera(Vector3(16.0f, 5.0f, 40.0f), Vector3(16.0f, 5.0f, 16.0f),
                  Vector3(0.0f, 1.0f, 0.0f), 2.0f, {-1.0f, 1.0f, -1.0f, 1.0f});
}

void testObserver() {
    std::cout << "Movimento do observador\n";
    const ObserverController controller(10.0f);

    Camera camera = levelCamera();
    MoveInput input;
    input.forward = true;
    check(controller.update(camera, input, 0.5f), "W move a câmera");
    check(near(camera.eye().z, 35.0f) && near(camera.eye().x, 16.0f) && near(camera.eye().y, 5.0f),
          "W anda 5 unidades para -z (a direção da visada)");
    check(near(camera.at().z, 11.0f), "At anda junto com o Eye");

    camera = levelCamera();
    input = MoveInput();
    input.backward = true;
    controller.update(camera, input, 0.5f);
    check(near(camera.eye().z, 45.0f), "S anda para trás");

    camera = levelCamera();
    input = MoveInput();
    input.right = true;
    controller.update(camera, input, 0.5f);
    check(near(camera.eye().x, 21.0f) && near(camera.eye().z, 40.0f), "D anda para a direita (+x)");
    input = MoveInput();
    input.left = true;
    controller.update(camera, input, 1.0f);
    check(near(camera.eye().x, 11.0f), "A anda para a esquerda");

    camera = levelCamera();
    input = MoveInput();
    input.up = true;
    controller.update(camera, input, 0.5f);
    check(near(camera.eye().y, 10.0f), "Q sobe");
    input = MoveInput();
    input.down = true;
    controller.update(camera, input, 0.5f);
    check(near(camera.eye().y, 5.0f), "E desce");
    controller.update(camera, input, 5.0f);
    check(near(camera.eye().y, ObserverController::kMinEyeHeight),
          "E não deixa o olho passar do chão (altura mínima)");

    camera = levelCamera();
    input = MoveInput();
    input.forward = true;
    input.right = true;
    const Vector3 before = camera.eye();
    controller.update(camera, input, 0.5f);
    check(near((camera.eye() - before).length(), 5.0f), "na diagonal a velocidade é a mesma");

    camera = levelCamera();
    input = MoveInput();
    input.forward = true;
    input.backward = true;
    check(!controller.update(camera, input, 0.5f), "W e S juntos se anulam");
    check(!controller.update(camera, MoveInput(), 0.5f), "sem tecla, nada se move");

    // Olhando de cima para baixo, W não pode "afundar" a câmera: anda no plano.
    ViewState top;
    top.setMode(ViewMode::TopDown);
    input = MoveInput();
    input.forward = true;
    const Vector3 topBefore = top.camera().eye();
    controller.update(top.camera(), input, 0.5f);
    check(near(top.camera().eye().y, topBefore.y) && near(top.camera().eye().z, topBefore.z - 5.0f),
          "na planta, W anda para o topo da imagem (-z) sem mudar a altura");
}

void testPanel() {
    std::cout << "Painel de botões\n";
    PanelClick click;
    const int width = 500;
    check(ControlPanel::hit(10, 5, width, click) && click.kind == PanelClick::Kind::SetMode &&
              click.mode == ViewMode::Perspective,
          "primeiro botão: perspectiva");
    check(ControlPanel::hit(475, 5, width, click) && click.kind == PanelClick::Kind::ZoomOut,
          "último botão: zoom out");
    check(ControlPanel::hit(425, 5, width, click) && click.kind == PanelClick::Kind::ZoomIn,
          "penúltimo botão: zoom in");
    check(!ControlPanel::hit(10, ControlPanel::kHeight, width, click), "abaixo da faixa não é painel");
    check(!ControlPanel::hit(-1, 5, width, click), "fora da imagem não é painel");

    // Todo pixel da faixa pertence a algum botão.
    bool all = true;
    for (int x = 0; x < width; ++x) {
        all = all && ControlPanel::hit(x, 0, width, click);
    }
    check(all, "a faixa inteira está coberta por botões");
}

void testApplication(const std::string& outDir) {
    std::cout << "Aplicação (cena, câmera, pick)\n";
    Application app(500);

    MoveInput none;
    const Image& first = app.frame(none, 0.016f);
    check(first.width == 500 && first.height == 500 && first.pixels.size() == 500u * 500u * 3u,
          "o quadro tem 500 x 500 pixels RGB");
    if (!outDir.empty()) {
        first.savePpm(outDir + "/app_inicial.ppm");
    }

    // O painel desenhou o botão ativo (laranja) sobre a imagem.
    const std::size_t activeAt = (static_cast<std::size_t>(4) * 500 + 20) * 3;
    check(first.pixels[activeAt] == 200 && first.pixels[activeAt + 1] == 140,
          "o botão do modo ativo está destacado");

    app.onKey('4');
    check(app.view().mode() == ViewMode::Cabinet, "tecla 4 troca para oblíqua cabinet");
    app.onKey('1');
    check(app.view().mode() == ViewMode::Perspective, "tecla 1 volta para perspectiva");
    app.onKey('+');
    check(near(app.view().zoomLevel(), 1.25f), "tecla + faz zoom in");
    app.onKey('-');
    app.onKey('-');
    check(near(app.view().zoomLevel(), 1.0f / 1.25f), "tecla - faz zoom out");
    app.view().zoom(1.25f);

    app.clickPixel(255, 10);  // sexto botão (2 PT), na faixa de cima
    check(app.view().mode() == ViewMode::TwoPoint, "clique no botão 2 PT troca o modo");
    app.onKey('1');

    // Pick: um clique no centro cai em algum objeto; um clique no canto cai no fundo.
    app.clickPixel(250, 250);
    check(!app.selectedName().empty(), "clique no centro seleciona um objeto: " + app.selectedName());
    app.clickPixel(5, 495);
    check(app.selectedName().empty(), "clique no fundo não seleciona nada");
    check(app.title().find("Perspectiva") != std::string::npos, "o título mostra o modo");

    // Cada região do pátio é identificada pelo objeto certo.
    app.onKey('8');  // planta
    app.frame(none, 0.016f);
    // Na planta: x cresce para a direita e z para baixo; a janela (em unidades do mundo) cobre a imagem.
    const Window window = app.view().camera().window();
    const float scale = 500.0f / (window.xmax - window.xmin);
    auto pixelOf = [&](float x, float z) {
        return std::make_pair(static_cast<int>(250 + (x - 16.0f) * scale),
                              static_cast<int>(250 + (z - 16.0f) * scale));
    };
    auto pickAt = [&](float x, float z) {
        const auto p = pixelOf(x, z);
        app.clickPixel(p.first, p.second);
        return app.selectedName();
    };
    check(pickAt(27.0f, 16.0f).find("Casa da direita") != std::string::npos,
          "planta: (27, 16) é a casa da direita");
    check(pickAt(26.0f, 5.0f).find("Árvore") != std::string::npos, "planta: (26, 5) é a árvore");
    check(pickAt(16.0f, 5.0f).find("Arthur") != std::string::npos,
          "planta: (16, 5) é a casa do Arthur");

    // Movimento: enquanto anda a imagem é grosseira, mas é gerada.
    app.onKey('1');
    MoveInput walking;
    walking.forward = true;
    const Vector3 eyeBefore = app.view().camera().eye();
    app.frame(walking, 0.1f);
    check((app.view().camera().eye() - eyeBefore).length() > 0.1f, "W na aplicação move a câmera");
    const Image& fine = app.frame(none, 0.016f);
    check(fine.width == 500, "ao parar, uma imagem completa é gerada");
    if (!outDir.empty()) {
        fine.savePpm(outDir + "/app_depois_de_andar.ppm");
        app.onKey('4');
        app.frame(none, 0.016f).savePpm(outDir + "/app_cabinet.ppm");
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    testObserver();
    testPanel();
    testApplication(argc > 1 ? argv[1] : "");
    std::cout << (failures == 0 ? "\nTodas as conferências passaram.\n"
                                : "\nHá conferências que falharam.\n");
    return failures == 0 ? 0 : 1;
}
