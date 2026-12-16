// Teste sem janela da parte interativa: movimento do observador, painel de botões,
// teclas de comando, pick e edição (mover e pintar o objeto selecionado). Usa a Application exatamente como a janela usaria.
// Compilar e rodar, a partir da raiz do projeto (sem Display.cpp nem main.cpp):
//   g++ -std=c++17 -O2 -pthread -Iinclude tools/app_test.cpp $(ls src/*/*.cpp | grep -v ui/Display.cpp) -o app_test
//   ./app_test [pasta_para_as_imagens]
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "materials/Material.h"
#include "objects/Mesh.h"
#include "scene/EditableObject.h"
#include "transform/Quaternion.h"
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
    check(ControlPanel::hit(495, 5, width, click) && click.kind == PanelClick::Kind::ResetScene,
          "último botão: resetar a cena");
    check(ControlPanel::hit(430, 5, width, click) && click.kind == PanelClick::Kind::ZoomOut,
          "penúltimo botão: zoom out");
    check(ControlPanel::hit(385, 5, width, click) && click.kind == PanelClick::Kind::ZoomIn,
          "antepenúltimo botão: zoom in");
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
    // O botão pode estar em outra aba: abre as abas até achar.
    if (!EditPanel::findButton(app.panelState(), label, x, y)) {
        bool found = false;
        for (int t = 0; t < kEditTabCount && !found; ++t) {
            app.setTab(static_cast<EditTab>(t));
            found = EditPanel::findButton(app.panelState(), label, x, y);
        }
        if (!found) {
            check(false, "o painel tem o botão " + label);
            return;
        }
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

// Direção da visada (unitária) da câmera.
Vector3 viewDirection(const Camera& camera) {
    return (-camera.w()).normalized();
}

// Deixa passar uns 3 segundos de quadros (cada quadro conta no máximo 0,1 s).
void letToastPass(Application& app) {
    const MoveInput none;
    for (int i = 0; i < 30; ++i) {
        app.frame(none, 0.1f);
    }
}

void testInterface(const std::string& outDir) {
    std::cout << "Interface: girar a vista, roda do mouse, vista inicial, salvar imagem, hover\n";

    // --- girar a vista (botão direito + arrastar)
    {
        Camera camera = levelCamera();
        const Vector3 eyeBefore = camera.eye();
        check(!ObserverController::look(camera, 0.0f, 0.0f), "girar 0 não muda nada");
        check(ObserverController::look(camera, 0.5f, 0.0f), "girar devolve true");
        check(near((camera.eye() - eyeBefore).length(), 0.0f), "girar não tira o olho do lugar");
        const Vector3 dir = viewDirection(camera);
        check(dir.x > 0.4f && dir.z < 0.0f && near(dir.y, 0.0f), "yaw positivo vira para a direita (+x)");
        check(near((camera.at() - camera.eye()).length(), 24.0f, 0.05f),
              "a distância Eye-At é mantida");

        ObserverController::look(camera, -0.5f, 0.0f);
        check(near(viewDirection(camera).x, 0.0f) && near(viewDirection(camera).z, -1.0f),
              "girar e desgirar volta à visada original");

        ObserverController::look(camera, 0.0f, 0.3f);
        check(viewDirection(camera).y > 0.25f, "pitch positivo olha para cima");
        ObserverController::look(camera, 0.0f, 10.0f);
        check(viewDirection(camera).y < 0.999f && viewDirection(camera).y > 0.99f,
              "o olhar para cima é limitado (nunca vira de ponta-cabeça)");
        check(camera.v().y > 0.0f, "o 'para cima' da imagem continua para cima");
        ObserverController::look(camera, 0.0f, -20.0f);
        check(viewDirection(camera).y < -0.99f && camera.v().y > 0.0f,
              "o olhar para baixo também é limitado");

        // Depois de girar, W anda na nova direção (no plano do chão).
        camera = levelCamera();
        ObserverController::look(camera, 3.14159265f / 2.0f, 0.0f);  // 90 graus para a direita
        const ObserverController controller(10.0f);
        MoveInput input;
        input.forward = true;
        const Vector3 before = camera.eye();
        controller.update(camera, input, 0.5f);
        check(near(camera.eye().x - before.x, 5.0f, 0.01f) && near(camera.eye().z - before.z, 0.0f, 0.01f),
              "depois de girar 90 graus, W anda para +x");
    }

    Application app;
    const MoveInput none;
    app.frame(none, 0.016f);

    // --- a Application usa o giro e renderiza rápido enquanto gira
    {
        const Vector3 before = viewDirection(app.view().camera());
        app.onLook(100.0, -40.0);
        const Vector3 after = viewDirection(app.view().camera());
        check((after - before).length() > 0.1f, "onLook gira a vista da aplicação");
        const Image& moving = app.frame(none, 0.016f);
        check(moving.width == app.frameWidth(), "o quadro continua com o tamanho certo");
        const Image& fine = app.frame(none, 0.016f);
        check(fine.width == app.frameWidth(), "ao parar de girar, vem a imagem completa");
    }

    // --- roda do mouse
    {
        const float zoom = app.view().zoomLevel();
        app.onScroll(1.0);
        check(near(app.view().zoomLevel(), zoom * 1.25f, 1e-3f), "um clique da roda aproxima 1,25x");
        app.onScroll(-1.0);
        check(near(app.view().zoomLevel(), zoom, 1e-3f), "e um clique para trás desfaz");
        app.onScroll(0.0);
        check(near(app.view().zoomLevel(), zoom, 1e-3f), "roda parada não faz nada");
        app.onScroll(1000.0);
        check(app.view().zoomLevel() < zoom * 4000.0f, "uma rolagem enorme é limitada");
        app.onKey('0');
    }

    // --- vista inicial
    {
        app.onKey('6');
        app.onKey('+');
        app.onLook(200.0, 0.0);
        app.onKey('0');
        const ViewState fresh;
        check(app.view().mode() == ViewMode::Perspective, "0 volta à perspectiva");
        check(near(app.view().zoomLevel(), 1.0f), "0 volta ao zoom 1x");
        check(near((app.view().camera().eye() - fresh.camera().eye()).length(), 0.0f) &&
                  near((app.view().camera().at() - fresh.camera().at()).length(), 0.0f),
              "0 volta à câmera inicial");
        check(app.statusText() == "VISTA INICIAL", "a barra de status avisa que voltou");
    }

    // --- hover nos botões de cima
    {
        letToastPass(app);
        app.hoverPixel(250, 100);
        check(app.hoveredButton() == -1, "mouse na cena: nenhum botão destacado");
        check(app.statusText().find("PERSPECTIVA") == std::string::npos ||
                  app.statusText().find("ZOOM") != std::string::npos,
              "sem botão, a barra mostra o estado da câmera");
        app.hoverPixel(5, 10);
        check(app.hoveredButton() == 0, "mouse no primeiro botão: ele é o destacado");
        check(app.statusText().find("TECLA 1") != std::string::npos,
              "e a barra de status explica o botão");
        app.hoverPixel(495, 10);
        check(app.hoveredButton() == 10, "mouse no último botão (RESET)");
        app.hoverPixel(600, 10);
        check(app.hoveredButton() == -1, "mouse no painel de edição: nenhum botão");
        check(ControlPanel::buttonAt(499, 25, 500) == 10 && ControlPanel::buttonAt(0, 26, 500) == -1 &&
                  ControlPanel::buttonAt(-1, 5, 500) == -1,
              "buttonAt respeita as bordas da faixa");
        for (int i = 0; i < ControlPanel::kButtonCount; ++i) {
            const std::string text = ControlPanel::tooltip(i);
            bool drawable = !text.empty() && text.size() <= 80;
            for (char c : text) {
                drawable = drawable && PixelFont::hasGlyph(c);
            }
            check(drawable, std::string("a dica do botão ") + ControlPanel::label(i) +
                                " cabe na barra e só usa letras da fonte");
        }

        // O destaque muda a imagem.
        app.frame(none, 0.016f);
        app.hoverPixel(-1, -1);
        const Image plain = app.frame(none, 0.016f);
        app.hoverPixel(5, 10);
        const Image hover = app.frame(none, 0.016f);
        check(plain.pixels != hover.pixels, "o botão sob o mouse aparece diferente");
        app.hoverPixel(-1, -1);
    }

    // --- tela cheia: a imagem fica centralizada, sem esticar, e o mouse acompanha
    {
        // Janela 1920 x 1080 e imagem 760 x 500: escala 2,16, imagem de 1642 x 1080.
        double x = 0, y = 0;
        int w = 0, h = 0;
        mouseInDrawnImage(1920.0 / 2.0, 1080.0 / 2.0, 1920, 1080, 760, 500, x, y, w, h);
        int px = 0, py = 0;
        check(w == 1642 && h == 1080 && mouseToPixel(x, y, w, h, 760, 500, px, py) &&
                  (px == 379 || px == 380) && py == 250,
              "o centro da tela cheia cai no centro da imagem");
        check(!mouseToPixel(x - 1000.0, y, w, h, 760, 500, px, py),
              "o mouse na faixa preta (à esquerda) não clica em nada");
        mouseInDrawnImage(1918.0, 3.0, 1920, 1080, 760, 500, x, y, w, h);
        check(!mouseToPixel(x, y, w, h, 760, 500, px, py), "e à direita do desenho também não");
        mouseInDrawnImage(1920.0 - 140.0 - 2.0, 1080.0 - 2.0, 1920, 1080, 760, 500, x, y, w, h);
        check(mouseToPixel(x, y, w, h, 760, 500, px, py) && px >= 758 && py >= 498,
              "o canto de baixo à direita do desenho é o último pixel");
        mouseInDrawnImage(300.0, 200.0, 760, 500, 760, 500, x, y, w, h);
        check(x == 300.0 && y == 200.0 && w == 760 && h == 500,
              "numa janela da mesma proporção nada muda");
    }

    // --- barra de status
    {
        letToastPass(app);
        const std::string text = app.statusText();
        check(text.find("PERSPECTIVA") != std::string::npos || text.find("Perspectiva") != std::string::npos,
              "a barra de status mostra o modo");
        check(text.find("OLHO") != std::string::npos, "e a posição do olho");
        for (char c : PixelFont::toPanelText(text)) {
            if (!PixelFont::hasGlyph(c)) {
                check(false, std::string("a barra usa um caractere sem desenho: ") + c);
            }
        }
    }

    // --- salvar a imagem
    {
        const std::filesystem::path folder =
            std::filesystem::temp_directory_path() / "vila_app_test_capturas";
        std::filesystem::remove_all(folder);
        std::filesystem::create_directories(folder);
        const std::string first = app.saveImage(folder.string());
        const std::string second = app.saveImage(folder.string());
        check(!first.empty() && std::filesystem::exists(first), "P grava a primeira imagem");
        check(!second.empty() && second != first && std::filesystem::exists(second),
              "e a segunda não sobrescreve a primeira");
        check(first.find("captura_001.ppm") != std::string::npos &&
                  second.find("captura_002.ppm") != std::string::npos,
              "os nomes são captura_001, captura_002, ...");
        std::ifstream file(first, std::ios::binary);
        std::string magic;
        int width = 0;
        int height = 0;
        file >> magic >> width >> height;
        check(magic == "P6" && width == 500 && height == 500,
              "a imagem salva é só a cena (500 x 500, sem painéis)");
        check(app.statusText().find("IMAGEM SALVA") != std::string::npos,
              "a barra de status confirma que salvou");
        check(app.saveImage((folder / "nao_existe").string()).empty(),
              "pasta que não existe: devolve vazio, sem travar");
        file.close();  // no Windows, um arquivo aberto não pode ser apagado
        std::filesystem::remove_all(folder);
    }

    if (!outDir.empty()) {
        app.onKey('0');
        app.onLook(160.0, 30.0);
        app.hoverPixel(5, 10);
        app.frame(none, 0.016f);
        app.frame(none, 0.016f).savePpm(outDir + "/app_interface.ppm");
    }
}

// O número como os campos do painel mostram (2 casas).
std::string formatCenter(float value) {
    char text[32];
    std::snprintf(text, sizeof(text), "%.2f", value);
    return text;
}

// Digita um texto no campo que está aberto (como a janela faria, tecla a tecla).
void typeText(Application& app, const std::string& text) {
    for (char c : text) {
        app.onKey(c);
    }
}

// Clica no campo i da aba aberta (pelo centro dele no painel).
void clickField(Application& app, int field) {
    // O painel diz onde fica o centro do campo; o clique tem de abrir esse campo.
    int x = 0;
    int y = 0;
    EditClick click;
    if (EditPanel::findField(app.panelState(), field, x, y) &&
        EditPanel::hit(x, y, app.panelState(), click) &&
        click.action == EditAction::FocusField && click.field == field) {
        app.clickPixel(500 + x, y);
        return;
    }
    check(false, "o painel tem o campo " + std::to_string(field));
}

void testTransforms(const std::string& outDir) {
    std::cout << "Transformações por objeto (mover digitando, girar, escalar, cisalhar)\n";

    // --- EditableObject sozinho, com uma caixa de 2 x 1 x 1 que começa na origem.
    Material material(Color(0.5f, 0.5f, 0.5f), Color(0.5f, 0.5f, 0.5f), Color(0, 0, 0), 1.0f, nullptr);
    Mesh box(&material);
    box.addBox(Vector3(0, 0, 0), Vector3(2, 1, 1), 1.0f, 1.0f);
    const Vector3 center(1.0f, 0.5f, 0.5f);
    const Ray ray{Vector3(1.0f, 0.5f, 10.0f), Vector3(0.0f, 0.0f, -1.0f)};

    {
        EditableObject object(&box);
        Vector3 lo, hi;
        check(object.bounds(lo, hi) && near((lo - Vector3(0, 0, 0)).length(), 0.0f) &&
                  near((hi - Vector3(2, 1, 1)).length(), 0.0f),
              "a caixa envolvente do objeto sem transformação é a da malha");
        HitRecord hit;
        check(object.intersect(ray, 0.001f, 100.0f, hit) && near(hit.t, 9.0f),
              "sem giro, o raio acerta a face z = 1 (t = 9)");

        // Rotação de 90 graus em y em torno do centro (quatérnio).
        const Quaternion q = Quaternion::fromAxisAngle(Vector3(0, 1, 0), 3.14159265f / 2.0f);
        object.applyLinear(Matrix4::rotation(q), center);
        check(object.hasLinear(), "depois de girar, o objeto guarda a transformação");
        check(object.bounds(lo, hi) && near((lo - Vector3(0.5f, 0, -0.5f)).length(), 0.0f, 1e-3f) &&
                  near((hi - Vector3(1.5f, 1, 1.5f)).length(), 0.0f, 1e-3f),
              "girar 90 graus em y: a caixa de 2 x 1 vira 1 x 2 (em x e z), no mesmo centro");
        check(object.intersect(ray, 0.001f, 100.0f, hit) && near(hit.t, 8.5f, 1e-3f),
              "o raio agora acerta a face z = 1,5 (t = 8,5)");
        check(near(hit.normal.z, 1.0f, 1e-3f) && near(hit.point.z, 1.5f, 1e-3f),
              "a normal e o ponto de acerto acompanham o giro");

        // Mais 90 graus: a caixa volta à orientação (virada 180 graus), mesmas medidas.
        object.applyLinear(Matrix4::rotation(q), center);
        check(object.bounds(lo, hi) && near((lo - Vector3(0, 0, 0)).length(), 0.0f, 1e-3f) &&
                  near((hi - Vector3(2, 1, 1)).length(), 0.0f, 1e-3f),
              "as rotações se acumulam (180 graus: mesma caixa)");

        // Mover depois de girar.
        object.move(Vector3(3, 0, 0));
        check(object.bounds(lo, hi) && near(lo.x, 3.0f, 1e-3f), "mover depois de girar soma o deslocamento");

        object.resetPosition();
        check(!object.hasLinear() && object.bounds(lo, hi) && near(hi.x, 2.0f),
              "VOLTAR AO LUGAR desfaz também o giro");
    }
    {
        EditableObject object(&box);
        object.applyLinear(Matrix4::scale(Vector3(2, 2, 2)), center);
        Vector3 lo, hi;
        check(object.bounds(lo, hi) && near((lo - Vector3(-1, -0.5f, -0.5f)).length(), 0.0f, 1e-3f) &&
                  near((hi - Vector3(3, 1.5f, 1.5f)).length(), 0.0f, 1e-3f),
              "escala 2 em torno do centro: o centro fica e as medidas dobram");
        HitRecord hit;
        check(object.intersect(ray, 0.001f, 100.0f, hit) && near(hit.t, 8.5f, 1e-3f),
              "o raio acerta a face z = 1,5 da caixa escalada");
    }
    {
        EditableObject object(&box);
        object.applyLinear(Matrix4::shear(1, 0, 0, 0, 0, 0), center);  // x += y
        Vector3 lo, hi;
        check(object.bounds(lo, hi) && near(lo.x, -0.5f, 1e-3f) && near(hi.x, 2.5f, 1e-3f) &&
                  near(lo.y, 0.0f, 1e-3f) && near(hi.y, 1.0f, 1e-3f),
              "cisalhamento xy = 1 em torno do centro: x anda com y, y não muda");
        bool refused = false;
        try {
            object.applyLinear(Matrix4::shear(1, 0, 1, 0, 0, 0), center);  // singular
        } catch (const std::invalid_argument&) {
            refused = true;
        }
        check(refused, "cisalhamento sem inversa é recusado");
        check(object.bounds(lo, hi) && near(lo.x, -0.5f, 1e-3f), "e o objeto fica como estava");
    }

    // --- pela Application: o painel com abas e campos de texto
    Application app(500);
    const MoveInput none;
    app.onKey('8');
    app.frame(none, 0.016f);
    const Window window = app.view().camera().window();
    const float scale = 500.0f / (window.xmax - window.xmin);
    app.clickPixel(static_cast<int>(250 + (10.9f - 16.0f) * scale), static_cast<int>(250 + (16.2f - 16.0f) * scale));
    check(app.selectedName().find("Barril") != std::string::npos, "seleciona o barril");
    const int barril = app.selectedIndex();
    const Vector3 c0 = app.selectionCenter();
    check(c0.x > 10.0f && c0.x < 12.0f && c0.z > 15.5f && c0.z < 17.0f, "o centro do barril fica onde ele está");

    // abas
    check(app.tab() == EditTab::Move, "o painel abre na aba Mover");
    clickButton(app, "GIRAR");
    check(app.tab() == EditTab::Rotate, "clicar em GIRAR abre a aba");
    clickButton(app, "MOVER");
    check(app.tab() == EditTab::Move && EditPanel::fieldCount(EditTab::Move) == 3, "e MOVER volta");

    // digitar a posição
    check(app.panelState().fieldText.size() == 3 && app.panelState().fieldText[0] == formatCenter(c0.x),
          "sem digitar, os campos mostram a posição atual");
    clickField(app, 0);
    check(app.wantsText() && app.focusedField() == 0, "clicar num campo começa a digitação");
    typeText(app, "20.5");
    app.onKey('\t');
    typeText(app, "3");
    app.onKey('\t');
    typeText(app, "-2,5");
    check(app.panelState().fieldText[0] == "20.5" && app.panelState().fieldText[1] == "3" &&
              app.panelState().fieldText[2] == "-2.5",
          "os campos mostram o que foi digitado (a vírgula vira ponto)");
    typeText(app, "pw");
    check(app.panelState().fieldText[2] == "-2.5", "letras não entram no campo");
    app.onKey('\n');
    check(!app.wantsText(), "Enter fecha a digitação");
    const Vector3 c1 = app.selectionCenter();
    check(near(c1.x, 20.5f, 0.01f) && near(c1.y, 3.0f, 0.01f) && near(c1.z, -2.5f, 0.01f),
          "Enter leva o centro do barril para (20,5; 3; -2,5)");
    check(near(app.scene().editable(barril).totalOffset().x, 20.5f - c0.x, 0.01f),
          "o deslocamento do barril é a diferença");
    // Esc cancela, Backspace apaga
    clickField(app, 1);
    typeText(app, "9");
    app.onKey('\b');
    check(app.panelState().fieldText[1] == "", "Backspace apaga");
    app.onKey(27);
    check(!app.wantsText(), "Esc sai do campo");
    clickButton(app, "VOLTAR AO LUGAR");
    check(near((app.selectionCenter() - c0).length(), 0.0f, 0.01f), "VOLTAR AO LUGAR traz o centro de volta");
    clickField(app, 0);
    typeText(app, "abc");
    check(app.panelState().fieldText[0] == formatCenter(c0.x), "só dígitos, ponto e sinal de menos entram");
    app.onKey(27);
    clickButton(app, "MOVER");

    // girar pela aba
    clickButton(app, "GIRAR");
    check(app.panelState().preview.find("Q = (") == 0, "a aba Girar mostra o quatérnio");
    const Vector3 beforeRotation = app.selectionCenter();
    clickField(app, 3);
    typeText(app, "90");
    app.onKey('\n');
    check(app.scene().editable(barril).hasLinear(), "Enter na aba Girar aplica o giro");
    check(near((app.selectionCenter() - beforeRotation).length(), 0.0f, 0.02f),
          "o centro do barril não anda ao girar (gira em torno do próprio centro)");
    check(app.panelState().hasTransform, "o painel avisa que há giro");
    clickButton(app, "X+");  // gira mais 90 em x
    check(near((app.selectionCenter() - beforeRotation).length(), 0.0f, 0.05f), "os botões X+ Y+ Z+ também giram no lugar");
    clickButton(app, "VOLTAR AO LUGAR");
    check(!app.scene().editable(barril).hasLinear(), "VOLTAR AO LUGAR desfaz o giro");

    // eixo nulo
    clickField(app, 1);
    typeText(app, "0");
    app.onKey('\n');
    check(app.statusText().find("EIXO") != std::string::npos && !app.scene().editable(barril).hasLinear(),
          "eixo (0, 0, 0) é recusado");
    clickField(app, 1);
    typeText(app, "1");
    app.onKey(27);

    // escalar
    clickButton(app, "ESCALA");
    Vector3 lo, hi;
    app.scene().editable(barril).bounds(lo, hi);
    const float heightBefore = hi.y - lo.y;
    clickButton(app, "X2");
    app.scene().editable(barril).bounds(lo, hi);
    check(near(hi.y - lo.y, 2.0f * heightBefore, 0.02f), "ESCALA X2 dobra a altura do barril");
    check(near((app.selectionCenter() - beforeRotation).length(), 0.0f, 0.05f), "e ele cresce em torno do centro");
    clickField(app, 0);
    typeText(app, "0");
    app.onKey('\n');
    check(app.statusText().find("ZERO") != std::string::npos, "fator 0 é recusado");
    clickButton(app, "VOLTAR AO LUGAR");

    // cisalhar
    clickButton(app, "CISALHAR");
    check(EditPanel::fieldCount(EditTab::Shear) == 9,
          "a aba Cisalhar tem 6 fatores e 3 campos do ponto fixo");
    clickField(app, 0);
    typeText(app, "1");
    app.onKey('\n');
    check(app.scene().editable(barril).hasLinear(), "Enter na aba Cisalhar aplica o cisalhamento");
    app.scene().editable(barril).bounds(lo, hi);
    clickButton(app, "VOLTAR AO LUGAR");
    Vector3 lo2, hi2;
    app.scene().editable(barril).bounds(lo2, hi2);
    check(hi.x - lo.x > hi2.x - lo2.x + 0.1f, "cisalhar xy = 1 alarga a caixa do barril em x");

    // a imagem muda quando o objeto gira
    clickButton(app, "GIRAR");
    clickButton(app, "Y+");
    app.frame(none, 0.016f);
    const Image rotated = app.frame(none, 0.016f);
    clickButton(app, "VOLTAR AO LUGAR");
    app.frame(none, 0.016f);
    const Image original = app.frame(none, 0.016f);
    check(rotated.pixels != original.pixels, "girar o objeto muda a imagem");

    // o objeto inteiro gira junto
    clickButton(app, "GIRAR");
    clickButton(app, "Y+");
    bool all = true;
    for (int i : app.scene().groupOf(barril)) {
        all = all && app.scene().editable(i).hasLinear();
    }
    check(all, "o giro vale para todas as peças do objeto inteiro");
    clickButton(app, "SÓ ESTA PEÇA");
    clickButton(app, "VOLTAR AO LUGAR");
    check(!app.scene().editable(barril).hasLinear(), "só esta peça: volta só ela");
    for (int i : app.scene().groupOf(barril)) {
        app.scene().editable(i).resetPosition();
    }

    // resetar a cena: mexe em vários objetos e volta tudo de uma vez
    {
        clickButton(app, "GIRAR");
        clickButton(app, "Y+");
        clickButton(app, "MOVER");
        clickButton(app, "X+");
        clickButton(app, "VERMELHO");
        app.scene().editable(0).move(Vector3(1, 2, 3));
        app.scene().editable(0).applyLinear(Matrix4::scale(Vector3(2, 2, 2)), Vector3(0, 0, 0));
        app.scene().editable(5).setColor(Color(1, 0, 0));
        check(app.scene().editable(barril).hasLinear() && app.scene().editable(barril).hasOwnColor(),
              "antes de resetar, o barril está mexido");
        app.onKey('r');
        bool clean = true;
        for (int i = 0; i < app.scene().objectCount(); ++i) {
            const EditableObject& e = app.scene().editable(i);
            clean = clean && !e.hasLinear() && !e.hasOwnColor() && near(e.offset().length(), 0.0f);
        }
        check(clean, "a tecla R devolve todas as peças ao lugar, sem giro e na cor original");
        check(app.statusText() == "CENA RESETADA", "e avisa na barra de status");
        check(app.selectedIndex() == barril, "a seleção continua");

        app.scene().editable(barril).move(Vector3(2, 0, 0));
        app.clickPixel(495, 10);  // o botão RESET da faixa de cima
        check(near(app.scene().editable(barril).offset().length(), 0.0f), "o botão RESET também reseta");
        check(ControlPanel::tooltip(ControlPanel::kButtonCount - 1)[0] != '\0', "o botão RESET tem dica");
    }

    // setas
    {
        Application nav(500);
        nav.frame(none, 0.016f);
        const Vector3 before = (-nav.view().camera().w()).normalized();
        MoveInput arrows;
        arrows.turnRight = true;
        for (int i = 0; i < 5; ++i) nav.frame(arrows, 0.05f);
        const Vector3 after = (-nav.view().camera().w()).normalized();
        check((after - before).length() > 0.1f, "seta direita gira a vista");
        check(near((nav.view().camera().eye() - ViewState().camera().eye()).length(), 0.0f),
              "e não tira o olho do lugar");
        arrows = MoveInput();
        arrows.turnLeft = true;
        for (int i = 0; i < 5; ++i) nav.frame(arrows, 0.05f);
        check(near((-(nav.view().camera().w())).x, before.x, 0.01f), "seta esquerda desgira");
        arrows = MoveInput();
        arrows.turnUp = true;
        for (int i = 0; i < 5; ++i) nav.frame(arrows, 0.05f);
        check((-(nav.view().camera().w())).y > before.y + 0.05f, "seta para cima olha para cima");
        // com um campo aberto, as setas não giram nem W anda
        nav.onKey('8');
        nav.clickPixel(250, 250);
        clickField(nav, 0);
        check(nav.wantsText(), "clicar num campo abre a digitação");
        if (nav.wantsText()) {
            const Vector3 eye = nav.view().camera().eye();
            arrows = MoveInput();
            arrows.forward = true;
            arrows.turnLeft = true;
            nav.frame(arrows, 0.05f);
            check(near((nav.view().camera().eye() - eye).length(), 0.0f), "digitando, W não anda");
        }
    }

    if (!outDir.empty()) {
        Application shot(500);
        shot.onKey('8');
        shot.frame(none, 0.016f);
        shot.clickPixel(static_cast<int>(250 + (10.9f - 16.0f) * scale), static_cast<int>(250 + (16.2f - 16.0f) * scale));
        const char* tabs[4] = {"MOVER", "GIRAR", "ESCALA", "CISALHAR"};
        for (int t = 0; t < 4; ++t) {
            clickButton(shot, tabs[t]);
            if (t == 0) { clickField(shot, 0); typeText(shot, "20.5"); }
            if (t == 1) { clickField(shot, 3); typeText(shot, "45"); }
            shot.frame(none, 0.016f);
            shot.frame(none, 0.016f).savePpm(outDir + "/app_aba_" + std::to_string(t) + ".ppm");
        }
    }
}


// Digita os textos nos campos first, first + 1, ... da aba aberta (Tab passa ao próximo).
void typeFields(Application& app, int first, const std::vector<std::string>& texts) {
    clickField(app, first);
    for (int i = 0; i < (int)texts.size(); ++i) {
        if (i > 0) {
            app.onKey('\t');
        }
        typeText(app, texts[i]);
    }
}

// Centro da caixa de um grupo de peças da cena.
Vector3 groupCenter(const Scene& scene, const std::vector<int>& pieces) {
    Vector3 lo, hi, minimo, maximo;
    bool any = false;
    for (int i : pieces) {
        if (!scene.editable(i).bounds(lo, hi)) continue;
        if (!any) {
            minimo = lo;
            maximo = hi;
            any = true;
        }
        minimo = Vector3(std::fmin(minimo.x, lo.x), std::fmin(minimo.y, lo.y), std::fmin(minimo.z, lo.z));
        maximo = Vector3(std::fmax(maximo.x, hi.x), std::fmax(maximo.y, hi.y), std::fmax(maximo.z, hi.z));
    }
    return (minimo + maximo) * 0.5f;
}

void testNewPanel(const std::string& outDir) {
    std::cout << "Painel novo: câmera, luzes, ponto fixo, espelho, cópia e distância\n";
    const MoveInput none;
    const float PI = 3.14159265f;

    // ------------------------------------------- projectPoint (o contrário do generateRay)
    {
        Window janela;
        janela.xmin = -1.0f;
        janela.xmax = 1.5f;
        janela.ymin = -1.0f;
        janela.ymax = 0.8f;
        Camera camera(Vector3(3.0f, 4.0f, 20.0f), Vector3(12.0f, 2.0f, 5.0f),
                      Vector3(0.0f, 1.0f, 0.0f), 1.5f, janela);
        const char* nomes[3] = {"perspectiva", "ortográfica", "oblíqua"};
        for (int modo = 0; modo < 3; ++modo) {
            if (modo == 1) camera.setProjection(Projection::Orthographic);
            if (modo == 2) camera.setCabinet();
            bool volta = true;
            const int pixels[3][2] = {{0, 0}, {123, 456}, {499, 250}};
            for (int k = 0; k < 3; ++k) {
                const Ray raio = camera.generateRay(pixels[k][0], pixels[k][1], 500, 500);
                const Vector3 ponto = raio.origin + raio.direction * 7.0f;
                float px = 0.0f, py = 0.0f;
                if (!camera.projectPoint(ponto, 500, 500, px, py) ||
                    !near(px, pixels[k][0] + 0.5f, 1e-2f) || !near(py, pixels[k][1] + 0.5f, 1e-2f)) {
                    volta = false;
                }
            }
            float px = 0.0f, py = 0.0f;
            const bool atras = !camera.projectPoint(Vector3(-6.0f, 6.0f, 35.0f), 500, 500, px, py);
            check(volta && atras, std::string("projectPoint desfaz o generateRay (") + nomes[modo] +
                                      ") e recusa ponto atrás da câmera");
        }
    }

    // ---------------------------------------------------------------- câmera
    {
        Application app(500);
        app.frame(none, 0.016f);
        clickButton(app, "CÂMERA");
        check(app.tab() == EditTab::Camera && !app.panelState().hasSelection,
              "a página CÂMERA abre sem nenhum objeto selecionado");
        const Camera before = app.view().camera();
        check(app.panelState().fieldText.size() == 14u &&
                  app.panelState().fieldText[0] == formatCenter(before.eye().x) &&
                  app.panelState().fieldText[9] == formatCenter(before.focalDistance()),
              "os 14 campos mostram a câmera atual (Eye, At, Up, d e janela)");
        typeFields(app, 0, {"30", "20", "40"});
        app.onKey('\n');
        const Camera& c = app.view().camera();
        check(near(c.eye().x, 30.0f) && near(c.eye().y, 20.0f) && near(c.eye().z, 40.0f) &&
                  near((c.at() - before.at()).length(), 0.0f),
              "digitar Eye e apertar Enter põe o olho em (30, 20, 40), sem mudar o At");
        const Vector3 w = (c.eye() - c.at()).normalized();
        check(near(c.w().dot(w), 1.0f, 1e-4f) && near(c.u().dot(c.w()), 0.0f, 1e-4f),
              "w = (Eye - At)/|Eye - At| e u perpendicular a w");
        // Up paralelo a Eye - At: recusado, a câmera fica como estava.
        const Vector3 dir = c.eye() - c.at();
        typeFields(app, 6, {formatCenter(dir.x), formatCenter(dir.y), formatCenter(dir.z)});
        app.onKey('\n');
        check(app.statusText().find("UP") != std::string::npos && near(app.view().camera().up().y, 1.0f),
              "Up paralelo a Eye - At é recusado (Up é vetor, não ponto)");
        typeFields(app, 9, {"0"});
        app.onKey('\n');
        check(app.statusText().find("D (") != std::string::npos &&
                  near(app.view().camera().focalDistance(), before.focalDistance()),
              "d = 0 é recusado");
        // O texto recusado continua nos campos (para corrigir): volta o Up para (0, 1, 0).
        typeFields(app, 6, {"0", "1", "0", "4"});
        app.onKey('\n');
        check(near(app.view().camera().focalDistance(), 4.0f), "corrigindo o Up, d = 4 é aceito");
        typeFields(app, 10, {"-2", "2", "-0.5", "0.5"});
        clickButton(app, "APLICAR CÂMERA");
        check(near(app.view().camera().window().xmin, -2.0f) && near(app.view().camera().window().ymax, 0.5f),
              "a janela digitada vale (botão APLICAR CÂMERA)");
        typeFields(app, 3, {"1"});
        app.onKey(27);
        check(app.panelState().fieldText[3] == formatCenter(app.view().camera().at().x),
              "Esc cancela: o campo volta a mostrar a câmera atual");
        if (!outDir.empty()) {
            app.frame(none, 0.016f);
            app.frame(none, 0.016f).savePpm(outDir + "/app_camera.ppm");
        }
    }

    // ---------------------------------------------------------------- luzes
    {
        Application app(500);
        app.onKey('8');
        app.frame(none, 0.016f);
        clickButton(app, "LUZES");
        check(app.tab() == EditTab::Light && app.panelState().lightShortNames.size() == 5u &&
                  app.scene().lightCount() == 5,
              "a página LUZES mostra as 5 luzes (sem precisar clicar nelas)");
        int spot = -1, dir = -1, pont = -1;
        for (int i = 0; i < app.scene().lightCount(); ++i) {
            if (app.scene().lightKind(i) == LightKind::Spot) spot = i;
            if (app.scene().lightKind(i) == LightKind::Directional) dir = i;
            if (app.scene().lightKind(i) == LightKind::Point && pont < 0) pont = i;
        }
        check(spot >= 0 && dir >= 0 && pont >= 0, "há spot, direcional e pontual");
        bool todasDescritas = true;
        for (int i = 0; i < app.scene().lightCount(); ++i) {
            if (app.scene().lightAbout(i).empty()) todasDescritas = false;
        }
        check(todasDescritas && app.scene().lightName(dir) == "SOL" &&
                  app.scene().lightName(spot) == "LUMINÁRIA",
              "cada luz diz o que é no cenário (SOL, LUMINÁRIA...)");
        Vector3 lugar;
        check(app.scene().lightPosition(spot, lugar) && near(lugar.x, 16.6f) &&
                  !app.scene().lightPosition(dir, lugar),
              "o spot tem posição; a direcional não");

        // As marcas das luzes só aparecem na página LUZES.
        clickButton(app, app.scene().lightShortName(spot));
        app.frame(none, 0.016f);
        const Image comMarcas = app.frame(none, 0.016f);
        clickButton(app, "AJUDA");
        const Image semMarcas = app.frame(none, 0.016f);
        float mx = 0.0f, my = 0.0f;
        const bool naTela = app.view().camera().projectPoint(lugar, 500, 500, mx, my) &&
                            mx >= 0.0f && my >= 0.0f && mx < 500.0f && my < 500.0f;
        bool anelAmarelo = false;
        if (naTela) {
            // O anel amarelo (raio 7) em volta do lugar do spot.
            for (int dy = -8; dy <= 8; ++dy) {
                for (int dx = -8; dx <= 8; ++dx) {
                    const int x = static_cast<int>(mx) + dx;
                    const int y = static_cast<int>(my) + dy;
                    if (x < 0 || y < 0 || x >= 500 || y >= 500) continue;
                    const std::size_t i = (static_cast<std::size_t>(y) * comMarcas.width + x) * 3;
                    if (comMarcas.pixels[i] == 255 && comMarcas.pixels[i + 1] == 225 &&
                        comMarcas.pixels[i + 2] == 0) {
                        anelAmarelo = true;
                    }
                }
            }
        }
        check(naTela && anelAmarelo && comMarcas.pixels != semMarcas.pixels,
              "na página LUZES o spot escolhido ganha um anel amarelo na cena");
        if (!outDir.empty()) {
            comMarcas.savePpm(outDir + "/app_luzes_marcas.ppm");
        }
        clickButton(app, "LUZES");

        clickButton(app, app.scene().lightShortName(spot));
        check(app.selectedLight() == spot && app.panelState().fieldText.size() == 11u,
              "o spot tem 11 campos (R G B, posição, direção, ângulo interno e externo)");
        check(app.panelState().fieldText[9] == formatCenter(0.5f * 180.0f / PI),
              "o ângulo interno aparece em graus");
        const Image antes = app.frame(none, 0.016f);
        typeFields(app, 0, {"2", "2", "2"});
        app.onKey('\n');
        check(near(app.scene().spotLight(spot)->intensity().r, 2.0f), "Enter muda a intensidade do spot");
        typeFields(app, 6, {"0", "-1", "0", "20", "60"});
        app.onKey('\n');
        const SpotLight* s = app.scene().spotLight(spot);
        check(near(s->direction().y, -1.0f) && near(s->innerCutoff(), 20.0f * PI / 180.0f, 1e-4f) &&
                  near(s->outerCutoff(), 60.0f * PI / 180.0f, 1e-4f),
              "direção e abertura (20 e 60 graus) do spot mudam");
        app.frame(none, 0.016f);
        const Image depois = app.frame(none, 0.016f);
        check(antes.pixels != depois.pixels, "mexer no spot muda a imagem");
        typeFields(app, 9, {"70", "30"});
        app.onKey('\n');
        check(app.statusText().find("INTERNO") != std::string::npos &&
                  near(app.scene().spotLight(spot)->innerCutoff(), 20.0f * PI / 180.0f, 1e-4f),
              "interno maior que externo é recusado");
        typeFields(app, 0, {"-1"});
        app.onKey('\n');
        check(app.statusText().find("NEGATIVA") != std::string::npos, "intensidade negativa é recusada");

        clickButton(app, app.scene().lightShortName(dir));
        check(app.selectedLight() == dir && app.panelState().fieldText.size() == 6u,
              "a direcional tem 6 campos (R G B e a direção até a luz)");
        typeFields(app, 3, {"0", "0", "0"});
        app.onKey('\n');
        check(app.statusText().find("NULA") != std::string::npos, "direção nula é recusada");
        typeFields(app, 3, {"1", "1", "0"});
        app.onKey('\n');
        check(near(app.scene().directionalLight(dir)->directionToLight().x, 0.7071f, 1e-3f),
              "a direção do sol muda (e é normalizada)");

        // A sombra acompanha a luz pontual: mudar a posição muda a imagem.
        clickButton(app, app.scene().lightShortName(pont));
        check(app.selectedLight() == pont && app.panelState().fieldText.size() == 6u,
              "a pontual tem 6 campos (R G B e a posição)");
        app.frame(none, 0.016f);
        const Image luzAntes = app.frame(none, 0.016f);
        typeFields(app, 3, {"5", "11", "25"});
        app.onKey('\n');
        check(near(app.scene().pointLight(pont)->position().x, 5.0f), "a posição da pontual muda");
        app.frame(none, 0.016f);
        const Image luzDepois = app.frame(none, 0.016f);
        check(luzAntes.pixels != luzDepois.pixels, "mover a luz muda a imagem (e as sombras)");
        if (!outDir.empty()) {
            clickButton(app, app.scene().lightShortName(spot));
            app.frame(none, 0.016f).savePpm(outDir + "/app_luzes.ppm");
        }

        clickButton(app, "LUZES ORIGINAIS");
        check(near(app.scene().spotLight(spot)->intensity().r, 0.90f) &&
                  near(app.scene().pointLight(pont)->position().x, 15.0f) &&
                  near(app.scene().spotLight(spot)->outerCutoff(), 0.85f, 1e-5f),
              "LUZES ORIGINAIS devolve os valores do começo");
        typeFields(app, 0, {"3"});
        app.onKey('\n');
        app.onKey('r');
        check(near(app.scene().spotLight(spot)->intensity().r, 0.90f), "a tecla R também volta as luzes");
    }

    // ---------------------------------------------------------------- ponto fixo, espelho e cópia
    Application app(500);
    app.onKey('8');
    app.frame(none, 0.016f);
    const Window window = app.view().camera().window();
    const float scale = 500.0f / (window.xmax - window.xmin);
    auto clickAt = [&](float x, float z) {
        app.clickPixel(static_cast<int>(250 + (x - 16.0f) * scale),
                       static_cast<int>(250 + (z - 16.0f) * scale));
        return app.selectedName();
    };
    check(clickAt(10.9f, 16.2f).find("Barril") != std::string::npos, "seleciona o barril");
    const int barril = app.selectedIndex();
    const std::vector<int> pecas = app.scene().groupOf(barril);
    const Vector3 c0 = app.selectionCenter();

    // distância ao olho
    {
        const EditPanelState st = app.panelState();
        check(near(st.eyeDistance, (st.point - app.view().camera().eye()).length(), 1e-3f) &&
                  st.eyeDistance > 1.0f,
              "o painel mostra a distância do olho até o ponto clicado");
        app.view().camera().translate(Vector3(0.0f, -5.0f, 0.0f));
        check(near(app.panelState().eyeDistance, st.eyeDistance - 5.0f, 0.05f),
              "a distância acompanha a câmera (desceu 5: ficou 5 mais perto)");
        app.view().camera().translate(Vector3(0.0f, 5.0f, 0.0f));
    }

    // girar em torno de um ponto digitado: o centro vai para p + R (c - p)
    clickButton(app, "GIRAR");
    check(app.panelState().fieldText.size() == 7u && app.panelState().fieldText[4] == formatCenter(c0.x),
          "a aba Girar tem 7 campos; o ponto fixo vazio mostra o centro");
    typeFields(app, 4, {"12", "0", "16"});
    clickField(app, 3);
    typeText(app, "90");
    app.onKey('\n');
    {
        // R = 90 graus em y: (x, z) -> (z, -x), em relação ao ponto (12, ?, 16).
        const Vector3 d = c0 - Vector3(12.0f, 0.0f, 16.0f);
        const Vector3 esperado(12.0f + d.z, c0.y, 16.0f - d.x);
        check(near((app.selectionCenter() - esperado).length(), 0.0f, 0.05f),
              "girar 90 graus em torno do ponto (12, 0, 16) leva o centro para p + R(c - p)");
    }
    clickButton(app, "VOLTAR AO LUGAR");
    clickButton(app, "PONTO CLICADO");
    const Vector3 p = app.pickPoint();
    check(app.panelState().fieldText[4] == formatCenter(p.x) && app.panelState().fieldText[6] == formatCenter(p.z),
          "PONTO CLICADO copia o ponto do pick para os campos");
    clickButton(app, "Z+");
    check(near((app.pickPoint() - p).length(), 0.0f, 0.02f),
          "girando em torno do ponto clicado, esse ponto fica parado");
    clickButton(app, "CENTRO");
    check(app.panelState().fieldText[4] == formatCenter(app.selectionCenter().x), "CENTRO volta a usar o centro");
    clickButton(app, "VOLTAR AO LUGAR");

    // escala em torno de um ponto: o centro vai para p + 2 (c - p)
    clickButton(app, "ESCALA");
    typeFields(app, 3, {"10", "1", "16"});
    app.onKey('\n');  // Enter aplica os fatores (1, 1, 1): nada muda
    clickButton(app, "X2");
    {
        const Vector3 piv(10.0f, 1.0f, 16.0f);
        const Vector3 esperado = piv + (c0 - piv) * 2.0f;
        check(near((app.selectionCenter() - esperado).length(), 0.0f, 0.05f),
              "escala X2 em torno de (10, 1, 16) leva o centro para p + 2(c - p)");
    }
    clickButton(app, "VOLTAR AO LUGAR");

    // cisalhar em torno do ponto clicado: o ponto clicado fica parado
    clickButton(app, "CISALHAR");
    clickButton(app, "PONTO CLICADO");
    typeFields(app, 0, {"1"});
    app.onKey('\n');
    check(app.scene().editable(barril).hasLinear() && near((app.pickPoint() - p).length(), 0.0f, 0.02f),
          "cisalhar em torno do ponto clicado não tira esse ponto do lugar");
    typeFields(app, 0, {"0"});
    app.onKey(27);
    clickButton(app, "VOLTAR AO LUGAR");

    // esfera e cone também escalam e cisalham (o raio é que é transformado)
    {
        Application other(500);
        const int bola = findName(other.scene(), "Bola");
        const int cone = findName(other.scene(), "Luminária (cone)");
        Vector3 lo, hi, lo2, hi2;
        other.scene().editable(bola).bounds(lo, hi);
        other.scene().editable(bola).applyLinear(Matrix4::scale(Vector3(2, 1, 1)), (lo + hi) * 0.5f);
        other.scene().editable(bola).bounds(lo2, hi2);
        check(near(hi2.x - lo2.x, 2.0f * (hi.x - lo.x), 0.01f) && near(hi2.y - lo2.y, hi.y - lo.y, 0.01f),
              "a bola (esfera) vira um elipsoide: o dobro em x, igual em y");
        other.scene().editable(cone).bounds(lo, hi);
        other.scene().editable(cone).applyLinear(Matrix4::shear(1, 0, 0, 0, 0, 0), (lo + hi) * 0.5f);
        other.scene().editable(cone).bounds(lo2, hi2);
        check(hi2.x - lo2.x > hi.x - lo.x + 0.1f, "o cone também cisalha");
        const Vector3 centro = (lo2 + hi2) * 0.5f;
        const Ray raio{Vector3(centro.x, 50.0f, centro.z), Vector3(0.0f, -1.0f, 0.0f)};
        HitRecord hit;
        check(other.scene().editable(cone).intersect(raio, 1e-4f, 1e6f, hit),
              "e o raio acerta o cone cisalhado");
    }

    // espelhar o próprio objeto no plano x = 12
    clickButton(app, "ESPELHO");
    check(app.panelState().fieldText.size() == 6u, "a aba Espelho tem 6 campos (ponto e normal do plano)");
    typeFields(app, 0, {"12", "0", "0", "1", "0", "0"});
    app.onKey('\n');
    check(!app.scene().editable(barril).hasLinear(), "Enter na aba Espelho não escolhe sozinho");
    clickButton(app, "ESPELHAR O PRÓPRIO OBJETO");
    check(near(app.selectionCenter().x, 24.0f - c0.x, 0.02f) && near(app.selectionCenter().z, c0.z, 0.02f),
          "espelhar no plano x = 12 leva o centro de x para 24 - x");
    clickButton(app, "VOLTAR AO LUGAR");
    typeFields(app, 3, {"0", "0", "0"});
    app.onKey(27);
    clickButton(app, "ESPELHAR O PRÓPRIO OBJETO");
    check(app.statusText().find("NULA") != std::string::npos && !app.scene().editable(barril).hasLinear(),
          "normal nula é recusada");
    typeFields(app, 3, {"1", "0", "0"});
    app.onKey(27);

    // criar uma cópia espelhada
    const int antes = app.scene().objectCount();
    clickButton(app, "CRIAR CÓPIA ESPELHADA");
    const int copia = app.selectedIndex();
    check(app.scene().objectCount() == antes + (int)pecas.size(), "a cópia tem uma peça para cada peça do barril");
    check(copia >= antes && app.scene().isCopy(copia) && app.panelState().isCopy &&
              app.selectedName().find("Cópia espelhada 1") == 0,
          "a cópia fica selecionada e se chama Cópia espelhada 1");
    const std::vector<int> pecasCopia = app.scene().groupOf(copia);
    check(pecasCopia.size() == pecas.size(), "as peças da cópia formam um objeto inteiro");
    const Vector3 cc = groupCenter(app.scene(), pecasCopia);
    check(near(cc.x, 24.0f - c0.x, 0.02f) && near(groupCenter(app.scene(), pecas).x, c0.x, 0.02f),
          "a cópia fica do outro lado do plano e o original não sai do lugar");
    check(clickAt(24.0f - 10.9f, 16.2f).find("Cópia espelhada") == 0, "a cópia pode ser clicada (pick)");
    // A cópia segue o original: andar +1 em x no original = -1 em x na cópia.
    app.scene().editable(barril).move(Vector3(1.0f, 0.0f, 0.5f));
    for (int i : pecas) {
        if (i != barril) app.scene().editable(i).move(Vector3(1.0f, 0.0f, 0.5f));
    }
    const Vector3 cc2 = groupCenter(app.scene(), pecasCopia);
    check(near(cc2.x, cc.x - 1.0f, 0.02f) && near(cc2.z, cc.z + 0.5f, 0.02f),
          "a cópia segue o original, refletida (x troca de sinal, z igual)");
    // E pode ser editada sozinha.
    clickButton(app, "MOVER");
    clickButton(app, "Z+");
    check(app.scene().editable(copia).offset().length() > 0.01f, "a cópia também pode ser movida");
    // Plano pelo ponto clicado.
    clickButton(app, "ESPELHO");
    clickButton(app, "PLANO NO PONTO CLICADO");
    check(app.panelState().fieldText[4] == formatCenter(app.panelState().normal.y),
          "PLANO NO PONTO CLICADO usa o ponto e a normal do pick");
    if (!outDir.empty()) {
        app.frame(none, 0.016f);
        app.frame(none, 0.016f).savePpm(outDir + "/app_espelho.ppm");
        clickButton(app, "GIRAR");
        app.frame(none, 0.016f).savePpm(outDir + "/app_girar_ponto.ppm");
        clickButton(app, "CISALHAR");
        app.frame(none, 0.016f).savePpm(outDir + "/app_cisalhar.ppm");
        clickButton(app, "ESCALA");
        app.frame(none, 0.016f).savePpm(outDir + "/app_escala.ppm");
    }
    // RESET apaga as cópias e o pick continua certo.
    app.onKey('r');
    check(app.scene().objectCount() == antes && app.selectedIndex() == -1,
          "RESET apaga as cópias (e a seleção, que era uma cópia)");
    check(clickAt(10.9f, 16.2f).find("Barril") != std::string::npos, "depois do RESET o pick continua certo");
}

}  // namespace

int main(int argc, char* argv[]) {
    testObserver();
    testPanel();
    testApplication(argc > 1 ? argv[1] : "");
    testEditing(argc > 1 ? argv[1] : "");
    testInterface(argc > 1 ? argv[1] : "");
    testTransforms(argc > 1 ? argv[1] : "");
    testNewPanel(argc > 1 ? argv[1] : "");
    std::cout << (failures == 0 ? "\nTodas as conferências passaram.\n"
                                : "\nHá conferências que falharam.\n");
    return failures == 0 ? 0 : 1;
}
