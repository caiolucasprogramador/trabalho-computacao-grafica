#pragma once

#include "render/Renderer.h"
#include "render/ViewState.h"
#include "scene/Scene.h"
#include "ui/ControlPanel.h"
#include "ui/DisplayListener.h"
#include "ui/EditPanel.h"
#include "ui/ObserverController.h"
#include "ui/Picker.h"

#include <string>
#include <vector>

// A aplicação interativa: liga a cena, a câmera, o renderizador, o painel de botões,
// o movimento do observador, o pick e a edição do objeto selecionado.
// Não conhece a janela (só o DisplayListener).
//
// O quadro mostrado tem a imagem do ray casting (size x size) à esquerda e o painel
// de edição (EditPanel::WIDTH pixels) à direita.
class Application : public DisplayListener {
public:
    // size: lado da imagem em pixels (a cena é quadrada). Mínimo: o painel precisa caber.
    explicit Application(int size = 500);

    // DisplayListener
    const Image& frame(const MoveInput& input, float seconds) override;
    void onKey(char key) override;
    void onClick(double mouseX, double mouseY, int windowWidth, int windowHeight) override;
    void onDrag(double mouseX, double mouseY, int windowWidth, int windowHeight) override;
    std::string title() const override;

    // Clique já em pixel do quadro: botão do painel de cima, pick da cena ou
    // botão do painel de edição (à direita da cena).
    void clickPixel(int px, int py);
    // Arrasto já em pixel do quadro: se o clique começou numa barra de cor,
    // o valor dela acompanha o mouse.
    void dragPixel(int px, int py);
    void apply(const PanelClick& click);
    void applyEdit(const EditClick& click);

    // Tamanho do quadro inteiro (cena + painel de edição).
    int frameWidth() const { return size_ + EditPanel::WIDTH; }
    int frameHeight() const { return size_; }

    ViewState& view() { return view_; }
    Scene& scene() { return scene_; }
    const std::string& selectedName() const { return selectedName_; }
    // Posição do objeto selecionado em scene().objects(), ou -1.
    int selectedIndex() const { return selected_; }
    const std::string& lastPickText() const { return pickText_; }
    float moveStep() const { return moveStep_; }

    // O que o painel de edição está mostrando agora.
    EditPanelState panelState() const;

    // Posições (em scene().objects()) do que está sendo editado: todas as peças
    // do objeto inteiro, ou só a peça clicada. Vazio se nada estiver selecionado.
    std::vector<int> editedObjects() const;
    bool wholeObject() const { return wholeObject_; }
    // A cor das barras R, G, B.
    const Color& chosenColor() const { return chosenColor_; }

private:
    // Monta o quadro: cena + contorno do selecionado + painéis.
    void compose();

    static constexpr int kMovingStep = 3;  // resolução reduzida enquanto o observador anda
    static constexpr float kMaxFrameSeconds = 0.1f;
    static constexpr float kZoomStep = 1.25f;

    int size_;
    Scene scene_;
    ViewState view_;
    ObserverController observer_;
    Picker picker_;
    Image render_;                         // só a cena, size_ x size_
    std::vector<const Object*> hitObjects_;  // objeto visto em cada pixel de render_
    Image image_;                          // o quadro mostrado na janela
    bool dirty_ = true;          // a cena ou a câmera mudou: precisa renderizar de novo
    bool lastWasCoarse_ = false;
    bool quickRender_ = false;   // depois de mexer num objeto: primeiro uma imagem rápida
    bool composeNeeded_ = true;  // o quadro precisa ser montado de novo
    std::string selectedName_;
    std::string pickText_;

    // Seleção (pick) e edição.
    int selected_ = -1;
    PickResult pick_;
    Vector3 offsetAtPick_;  // deslocamento do objeto no momento do clique
    float moveStep_ = 0.5f;
    bool wholeObject_ = true;  // editar o objeto inteiro (true) ou só a peça (false)
    Color chosenColor_;        // a cor das barras R, G, B
    int draggingChannel_ = -1; // barra que está sendo arrastada (0 = R, 1 = G, 2 = B; -1 = nenhuma)
};
