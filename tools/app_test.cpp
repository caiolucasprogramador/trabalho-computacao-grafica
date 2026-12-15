// Teste sem janela da parte interativa: movimento do observador, painel de botões,
// teclas de comando, pick e edição (mover e pintar o objeto selecionado). Usa a Application exatamente como a janela usaria.
// Compilar e rodar, a partir da raiz do projeto (sem Display.cpp nem main.cpp):
//   g++ -std=c++17 -O2 -pthread -Iinclude tools/app_test.cpp $(ls src/*/*.cpp | grep -v ui/Display.cpp) -o app_test
//   ./app_test [pasta_para_as_imagens]
#include <cmath>
#include <iostream>
#include <string>

#include "ui/Application.h"
#include "ui/PixelFont.h"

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
    const int frameWidth = 500 + EditPanel::WIDTH;
    check(app.frameWidth() == frameWidth && first.width == frameWidth && first.height == 500 &&
              first.pixels.size() == static_cast<std::size_t>(frameWidth) * 500u * 3u,
          "o quadro tem a cena 500 x 500 e o painel de edição à direita");
    if (!outDir.empty()) {
        first.savePpm(outDir + "/app_inicial.ppm");
    }

    // O painel desenhou o botão ativo (laranja) sobre a imagem.
    const std::size_t activeAt = (static_cast<std::size_t>(4) * frameWidth + 20) * 3;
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
    check(pickAt(27.0f, 16.0f).find("Casa 72") != std::string::npos,
          "planta: (27, 16) é a casa 72 (direita, Caio)");
    check(pickAt(26.0f, 5.0f).find("Árvore") != std::string::npos, "planta: (26, 5) é a árvore");
    check(pickAt(16.0f, 5.0f).find("casas 14 e 71") != std::string::npos,
          "planta: (16, 5) é o telhado das casas do fundo (Arthur)");
    check(pickAt(5.0f, 5.0f).find("Casa 23") != std::string::npos,
          "planta: (5, 5) é a casa 23 (esquerda, Iuri)");
    check(pickAt(10.9f, 16.2f).find("Barril") != std::string::npos,
          "planta: (10,9; 16,2) é o barril");

    // Movimento: enquanto anda a imagem é grosseira, mas é gerada.
    app.onKey('1');
    MoveInput walking;
    walking.forward = true;
    const Vector3 eyeBefore = app.view().camera().eye();
    app.frame(walking, 0.1f);
    check((app.view().camera().eye() - eyeBefore).length() > 0.1f, "W na aplicação move a câmera");
    const Image& fine = app.frame(none, 0.016f);
    check(fine.width == frameWidth, "ao parar, uma imagem completa é gerada");
    if (!outDir.empty()) {
        fine.savePpm(outDir + "/app_depois_de_andar.ppm");
        app.onKey('4');
        app.frame(none, 0.016f).savePpm(outDir + "/app_cabinet.ppm");
    }
}

// Quantos pixels da parte da cena (x < 500) estão com a cor do contorno da seleção.
int outlinePixels(const Image& image) {
    int count = 0;
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < 500; ++x) {
            const std::size_t i = (static_cast<std::size_t>(y) * image.width + x) * 3;
            if (image.pixels[i] == 255 && image.pixels[i + 1] == 225 && image.pixels[i + 2] == 0) {
                ++count;
            }
        }
    }
    return count;
}

int findName(const Scene& scene, const std::string& text) {
    for (int i = 0; i < static_cast<int>(scene.names().size()); ++i) {
        if (scene.names()[i].find(text) != std::string::npos) {
            return i;
        }
    }
    return -1;
}

// Clica no botão do painel de edição que tem esse texto.
void clickButton(Application& app, const std::string& label) {
    int x = 0;
    int y = 0;
    if (!EditPanel::findButton(app.panelState(), label, x, y)) {
        check(false, "o painel tem o botão " + label);
        return;
    }
    app.clickPixel(500 + x, y);
}

void testEditing(const std::string& outDir) {
    std::cout << "Edição pela interface (mover e pintar)\n";
    Application app(500);
    MoveInput none;

    // A fonte do painel sabe escrever o nome de todos os objetos.
    bool allNames = true;
    for (const std::string& name : app.scene().names()) {
        const std::string text = PixelFont::toPanelText(name);
        for (char c : text) {
            allNames = allNames && PixelFont::hasGlyph(c) && c != '?';
        }
    }
    check(allNames, "a fonte do painel tem todas as letras dos nomes (acentos viram sem acento)");
    check(PixelFont::toPanelText("Árvore, maçaneta e balde caído") == "ARVORE, MACANETA E BALDE CAIDO",
          "toPanelText tira os acentos e passa para maiúsculas");
    check(PixelFont::wrap("UM DOIS TRES QUATRO", 9).size() == 3, "wrap quebra nas palavras");

    // Grupos (objeto inteiro).
    check(Scene::groupName("Barril (escala 0,75 x 1,5 x 0,75)") == "Barril" &&
              Scene::groupName("Barril: aro de cima") == "Barril" &&
              Scene::groupName("Bujão de gás 2 (translação): topo") == "Bujão de gás 2",
          "groupName corta no ':' e no ' ('");
    const int barrilCorpo = findName(app.scene(), "Barril (escala");
    check(app.scene().groupOf(barrilCorpo).size() == 3, "o barril inteiro tem 3 peças (corpo e 2 aros)");

    app.onKey('8');  // planta: x para a direita, z para baixo
    app.frame(none, 0.016f);
    const Window window = app.view().camera().window();
    const float scale = 500.0f / (window.xmax - window.xmin);
    auto clickAt = [&](float x, float z) {
        app.clickPixel(static_cast<int>(250 + (x - 16.0f) * scale),
                       static_cast<int>(250 + (z - 16.0f) * scale));
        return app.selectedName();
    };

    check(!app.panelState().hasSelection, "sem clique, o painel não tem seleção");
    check(clickAt(10.9f, 16.2f).find("Barril") != std::string::npos, "seleciona o barril");
    const int barril = app.selectedIndex();
    check(app.panelState().hasSelection && app.panelState().name.find("Barril") != std::string::npos,
          "o painel mostra o objeto do pick");
    check(app.wholeObject() && app.editedObjects().size() == 3, "por padrão edita o objeto inteiro");
    check(outlinePixels(app.frame(none, 0.016f)) > 20, "o barril ganha o contorno amarelo");

    clickButton(app, "1.0");
    check(near(app.moveStep(), 1.0f), "botão de passo 1.0");
    clickButton(app, "X+");
    clickButton(app, "X+");
    check(near(app.scene().editable(barril).offset().x, 2.0f), "dois cliques em X+ movem 2 em x");
    bool aros = true;
    for (int i : app.scene().groupOf(barril)) {
        aros = aros && near(app.scene().editable(i).offset().x, 2.0f);
    }
    check(aros, "os aros andam junto com o corpo");
    app.onKey('X');
    app.onKey('x');
    app.onKey('Z');
    app.onKey('z');
    check(near(app.scene().editable(barril).offset().x, 2.0f) &&
              near(app.scene().editable(barril).offset().z, 0.0f),
          "as teclas movem para os dois lados");

    app.frame(none, 0.016f);  // imagem rápida
    const Image& moved = app.frame(none, 0.016f);  // imagem completa
    if (!outDir.empty()) {
        moved.savePpm(outDir + "/app_barril_movido.ppm");
    }
    check(app.panelState().point.x > 11.5f, "o ponto do pick acompanha o objeto");
    check(clickAt(12.9f, 16.2f).find("Barril") != std::string::npos,
          "o pick acha o barril no lugar novo (x + 2)");
    check(clickAt(10.9f, 16.2f).find("Barril") == std::string::npos,
          "no lugar antigo não há mais barril (nem os aros)");

    clickAt(12.9f, 16.2f);
    clickButton(app, "VOLTAR AO LUGAR");
    check(near(app.scene().editable(barril).offset().length(), 0.0f), "VOLTAR AO LUGAR zera o deslocamento");

    // Só a peça: o corpo anda e os aros ficam.
    clickAt(10.9f, 16.2f);
    clickButton(app, "SÓ ESTA PEÇA");
    check(!app.wholeObject() && app.editedObjects().size() == 1, "SÓ ESTA PEÇA edita uma peça");
    clickButton(app, "Y+");
    const int aro = findName(app.scene(), "Barril: aro de cima");
    check(near(app.scene().editable(app.selectedIndex()).offset().y, 1.0f) &&
              near(app.scene().editable(aro).offset().y, 0.0f),
          "só a peça clicada se move");
    clickButton(app, "VOLTAR AO LUGAR");
    clickButton(app, "INTEIRO (3 PEÇAS)");
    check(app.wholeObject(), "volta a editar o objeto inteiro");
    app.frame(none, 0.016f);
    app.frame(none, 0.016f);

    // Cor: vermelho no barril inteiro.
    clickAt(10.9f, 16.2f);
    clickButton(app, "VERMELHO");
    check(app.scene().editable(barril).hasOwnColor() && app.panelState().colorIndex == 0,
          "o quadradinho vermelho pinta o barril");
    app.frame(none, 0.016f);
    const Image& painted = app.frame(none, 0.016f);
    const int bx = static_cast<int>(250 + (10.9f - 16.0f) * scale);
    const int by = static_cast<int>(250 + (16.2f - 16.0f) * scale);
    const std::size_t at = (static_cast<std::size_t>(by) * painted.width + bx) * 3;
    check(painted.pixels[at] > 2 * painted.pixels[at + 1] && painted.pixels[at] > 80,
          "o barril aparece vermelho na imagem");
    if (!outDir.empty()) {
        painted.savePpm(outDir + "/app_barril_vermelho.ppm");
    }
    check(near(app.chosenColor().r, 0.85f) && near(app.chosenColor().g, 0.12f),
          "o atalho VERMELHO também põe as barras na cor dele");

    // Cor livre pelas barras R, G, B: clicar num ponto da barra muda aquele canal.
    auto clickSlider = [&](int channel, float value) {
        int x = 0;
        int y = 0;
        EditPanel::sliderPoint(channel, value, x, y);
        app.clickPixel(500 + x, y);
    };
    clickSlider(0, 1.0f);
    clickSlider(1, 0.0f);
    clickSlider(2, 0.5f);
    const Color livre = app.scene().editable(barril).color();
    check(near(livre.r, 1.0f) && near(livre.g, 0.0f) && near(livre.b, 0.5f, 0.01f),
          "as barras pintam o barril de RGB (255, 0, 128)");
    check(app.panelState().colorIndex == -1 && app.panelState().hasOwnColor,
          "uma cor fora da paleta funciona (nenhum atalho fica marcado)");
    bool todasAsPecas = true;
    for (int i : app.scene().groupOf(barril)) {
        const Color c = app.scene().editable(i).color();
        todasAsPecas = todasAsPecas && near(c.r, 1.0f) && near(c.b, 0.5f, 0.01f);
    }
    check(todasAsPecas, "a cor vai para todas as peças do barril");

    // Arrastar: o clique começa na barra G e o mouse anda para a direita.
    int gx = 0;
    int gy = 0;
    EditPanel::sliderPoint(1, 0.6f, gx, gy);
    clickSlider(1, 0.2f);
    app.dragPixel(500 + gx, gy + 7);  // um pouco abaixo da barra ainda vale
    check(near(app.chosenColor().g, 0.6f, 0.01f) &&
              near(app.scene().editable(barril).color().g, 0.6f, 0.01f),
          "arrastar na barra G muda o verde para 0,6");
    app.dragPixel(500 + EditPanel::WIDTH - 1, gy);
    check(near(app.chosenColor().g, 1.0f), "arrastar além da ponta fica em 255");
    app.clickPixel(250, 495);  // clique fora do painel termina o arrasto
    app.dragPixel(500 + gx, gy);
    check(near(app.chosenColor().g, 1.0f), "sem clique na barra, arrastar não muda nada");

    clickAt(10.9f, 16.2f);
    app.frame(none, 0.016f);
    const Image& livreImg = app.frame(none, 0.016f);
    if (!outDir.empty()) {
        livreImg.savePpm(outDir + "/app_barril_rgb.ppm");
    }

    clickButton(app, "COR ORIGINAL");
    check(!app.scene().editable(barril).hasOwnColor(), "COR ORIGINAL tira a pintura");

    // Sem pintura, as barras começam com a cor do material no ponto clicado.
    clickAt(12.4f, 18.8f);  // a bola é vermelha (plástico, sem textura)
    check(app.selectedName() == "Bola" && app.chosenColor().r > 0.5f && app.chosenColor().g < 0.3f,
          "as barras começam com a cor da bola (vermelha)");
    clickAt(10.9f, 16.2f);

    clickButton(app, "DESMARCAR");
    check(app.selectedIndex() == -1 && !app.panelState().hasSelection, "DESMARCAR tira a seleção");
    app.onKey('X');
    check(near(app.scene().editable(barril).offset().x, 0.0f), "sem seleção, as teclas não movem nada");

    // Espelho: mover o original move o espelho, refletido no plano z = 20,05.
    Scene& scene = app.scene();
    const int janela = findName(scene, "janela da esquerda (moldura)");
    const int espelho = findName(scene, "janela da direita (espelho da esquerda)");
    check(janela >= 0 && espelho >= 0, "acha a janela e o espelho dela");
    if (janela >= 0 && espelho >= 0) {
        check(scene.editable(espelho).mirrorOriginal() == &scene.editable(janela),
              "o espelho está ligado ao original");
        scene.editable(janela).move(Vector3(-1.0f, 0.5f, 1.0f));
        Vector3 d = scene.editable(espelho).totalOffset();
        check(near(d.x, -1.0f) && near(d.y, 0.5f) && near(d.z, -1.0f),
              "original anda (-1; 0,5; 1) => espelho anda (-1; 0,5; -1): só z se inverte");
        scene.editable(janela).setColor(EditPanel::paletteColor(4));
        check(scene.editable(espelho).paintMaterial() == scene.editable(janela).paintMaterial(),
              "o espelho fica com a cor do original");
        scene.editable(espelho).setColor(EditPanel::paletteColor(1));
        check(scene.editable(espelho).paintMaterial() != scene.editable(janela).paintMaterial(),
              "mas pode ter cor própria");
        scene.editable(espelho).move(Vector3(0.0f, 0.0f, 0.5f));
        check(near(scene.editable(espelho).totalOffset().z, -0.5f),
              "o espelho também pode ser movido sozinho");
        if (!outDir.empty()) {
            app.onKey('1');
            app.view().camera().lookAt(Vector3(14.0f, 4.0f, 21.0f), Vector3(23.0f, 3.2f, 20.0f),
                                       Vector3(0.0f, 1.0f, 0.0f));
            app.frame(none, 0.016f).savePpm(outDir + "/app_espelho.ppm");
        }
        scene.editable(janela).resetPosition();
        scene.editable(espelho).resetPosition();

        // A casa 72 inteira anda +1 em z: o plano do espelho anda junto, então a
        // janela espelhada anda +1 (igual à casa), e não -1.
        app.onKey('8');
        app.frame(none, 0.016f);
        check(clickAt(27.0f, 16.0f).find("Casa 72") != std::string::npos, "seleciona a casa 72");
        clickButton(app, "1.0");
        app.onKey('Z');
        check(near(scene.editable(janela).totalOffset().z, 1.0f) &&
                  near(scene.editable(espelho).totalOffset().z, 1.0f),
              "casa 72 inteira +1 em z: as duas janelas andam +1");
        clickButton(app, "SÓ ESTA PEÇA");
        clickButton(app, "VOLTAR AO LUGAR");
        clickButton(app, "INTEIRO (" + std::to_string(scene.groupOf(janela).size()) + " PEÇAS)");
        clickButton(app, "VOLTAR AO LUGAR");
        check(near(scene.editable(espelho).totalOffset().length(), 0.0f), "e tudo volta ao lugar");
    }
    if (!outDir.empty()) {
        // O quadro com o painel cheio (uma seleção) para conferir de olho.
        app.onKey('1');
        app.frame(none, 0.016f);
        app.clickPixel(250, 300);
        app.frame(none, 0.016f).savePpm(outDir + "/app_painel.ppm");
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    testObserver();
    testPanel();
    testApplication(argc > 1 ? argv[1] : "");
    testEditing(argc > 1 ? argv[1] : "");
    std::cout << (failures == 0 ? "\nTodas as conferências passaram.\n"
                                : "\nHá conferências que falharam.\n");
    return failures == 0 ? 0 : 1;
}
