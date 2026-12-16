#pragma once

#include "camera/Camera.h"
#include "core/HitRecord.h"
#include "objects/Object.h"

#include <string>
#include <vector>

// Resultado de um pick (um clique na imagem).
struct PickResult {
    bool found = false;  // false: o clique foi no céu (nenhum objeto)
    int index = -1;      // posição do objeto na lista do Picker
    std::string name;    // nome dado ao objeto em Picker::add
    HitRecord hit;       // ponto, normal, distância t, u, v, material e objeto
};

// Pick: descobre qual objeto está "embaixo" de um pixel da imagem.
// Ideia: lançar um raio da câmera passando por aquele pixel (o mesmo raio
// que o ray casting usa para pintá-lo) e ver qual objeto ele atinge primeiro.
//
// Uso:
//   Picker picker;
//   picker.add(&bola, "Bola");
//   picker.add(&barril, "Barril");
//   PickResult r = picker.pick(camera, px, py, 500, 500);
//   if (r.found) { ... r.name, r.hit.point ... }
class Picker {
public:
    // Registra um objeto que pode ser selecionado.
    // Dá erro (std::invalid_argument) se object for nullptr.
    // O Picker não é dono do objeto: guarda só o endereço.
    void add(const Object* object, const std::string& name);

    // Esquece todos os objetos registrados (para registrar de novo a lista nova
    // da cena, depois de apagar as cópias espelhadas).
    void clear() { entries_.clear(); }

    // Lança o raio pelo pixel (px, py) de uma imagem width x height
    // (pixel (0, 0) = canto superior esquerdo) e devolve o objeto mais próximo.
    PickResult pick(const Camera& camera, int px, int py, int width, int height) const;

    // Texto com as informações do pick, para mostrar no terminal ou na interface.
    static std::string describe(const PickResult& result);

    int objectCount() const { return (int)entries_.size(); }
    const std::string& name(int index) const { return entries_[index].name; }
    const Object* object(int index) const { return entries_[index].object; }

private:
    struct Entry {
        const Object* object;
        std::string name;
    };
    std::vector<Entry> entries_;
};

// Em tela cheia a imagem é desenhada com a maior escala que cabe na janela, sem
// esticar e centralizada (sobram faixas pretas). Esta função leva a posição do mouse
// na janela para a posição dentro dessa área desenhada: x e y saem relativos ao
// canto dela e width e height saem com o tamanho dela, prontos para o mouseToPixel.
// Se a imagem tem a mesma proporção da janela, nada muda.
void mouseInDrawnImage(double mouseX, double mouseY, int windowWidth, int windowHeight,
                       int imageWidth, int imageHeight, double& x, double& y, int& width,
                       int& height);

// Converte a posição do mouse (como o GLFW informa: em coordenadas da janela,
// (0, 0) no canto superior esquerdo) para o pixel da imagem renderizada.
// A janela e a imagem podem ter tamanhos diferentes (por exemplo, telas com
// escala de 150%). Devolve false se o mouse estiver fora da janela.
bool mouseToPixel(double mouseX, double mouseY, int windowWidth, int windowHeight,
                  int imageWidth, int imageHeight, int& px, int& py);
