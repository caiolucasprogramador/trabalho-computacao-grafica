#include "ui/Picker.h"

#include <iomanip>
#include <sstream>
#include <stdexcept>

void Picker::add(const Object* object, const std::string& name) {
    if (object == nullptr) {
        throw std::invalid_argument("Picker: o objeto não pode ser nullptr");
    }
    Entry e;
    e.object = object;
    e.name = name;
    entries_.push_back(e);
}

PickResult Picker::pick(const Camera& camera, int px, int py, int width, int height) const {
    PickResult result;

    // 1) O raio que sai do olho e passa pelo centro do pixel clicado.
    Ray ray = camera.generateRay(px, py, width, height);

    // 2) Testamos todos os objetos e ficamos com o mais próximo.
    //    É o mesmo truque do Mesh e do Cylinder: a cada acerto, tMax diminui
    //    para o t encontrado, então só conta um objeto que esteja mais perto.
    //    tMin é um número pequeno e positivo: só vale o que está na frente do olho.
    float tMax = 1e30f;
    for (int i = 0; i < (int)entries_.size(); i++) {
        if (entries_[i].object->intersect(ray, 1e-4f, tMax, result.hit)) {
            tMax = result.hit.t;
            result.found = true;
            result.index = i;
        }
    }

    if (result.found) {
        result.name = entries_[result.index].name;
    }
    return result;
}

std::string Picker::describe(const PickResult& result) {
    if (!result.found) {
        return "Nenhum objeto selecionado (clique no fundo)";
    }

    // ostringstream: monta um texto com <<, do mesmo jeito que o std::cout.
    // fixed + setprecision(2): números com 2 casas depois da vírgula.
    std::ostringstream texto;
    texto << std::fixed << std::setprecision(2);
    texto << "Objeto: " << result.name << "\n";
    texto << "Ponto:  (" << result.hit.point.x << ", " << result.hit.point.y << ", "
          << result.hit.point.z << ")\n";
    texto << "Normal: (" << result.hit.normal.x << ", " << result.hit.normal.y << ", "
          << result.hit.normal.z << ")\n";
    texto << "Distância da câmera: " << result.hit.t << "\n";
    texto << "Textura (u, v): (" << result.hit.u << ", " << result.hit.v << ")";
    return texto.str();
}

bool mouseToPixel(double mouseX, double mouseY, int windowWidth, int windowHeight,
                  int imageWidth, int imageHeight, int& px, int& py) {
    if (mouseX < 0.0 || mouseY < 0.0 || mouseX >= windowWidth || mouseY >= windowHeight) {
        return false;  // fora da janela
    }

    // Regra de três: a posição na janela, em proporção (de 0 a 1),
    // vezes o tamanho da imagem. O (int) descarta a parte depois da vírgula,
    // que é o que queremos: x = 3.7 está dentro do pixel 3.
    px = (int)(mouseX / windowWidth * imageWidth);
    py = (int)(mouseY / windowHeight * imageHeight);

    // Segurança contra arredondamento bem na borda direita/de baixo.
    if (px >= imageWidth) {
        px = imageWidth - 1;
    }
    if (py >= imageHeight) {
        py = imageHeight - 1;
    }
    return true;
}

void mouseInDrawnImage(double mouseX, double mouseY, int windowWidth, int windowHeight,
                       int imageWidth, int imageHeight, double& x, double& y, int& width,
                       int& height) {
    x = mouseX;
    y = mouseY;
    width = windowWidth;
    height = windowHeight;
    if (imageWidth <= 0 || imageHeight <= 0 || windowWidth <= 0 || windowHeight <= 0) {
        return;
    }
    const double scaleX = static_cast<double>(windowWidth) / imageWidth;
    const double scaleY = static_cast<double>(windowHeight) / imageHeight;
    const double scale = scaleX < scaleY ? scaleX : scaleY;
    const double drawnWidth = imageWidth * scale;
    const double drawnHeight = imageHeight * scale;
    x = mouseX - (windowWidth - drawnWidth) / 2.0;
    y = mouseY - (windowHeight - drawnHeight) / 2.0;
    width = static_cast<int>(drawnWidth + 0.5);
    height = static_cast<int>(drawnHeight + 0.5);
}
