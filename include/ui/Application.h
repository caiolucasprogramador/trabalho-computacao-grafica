#pragma once

#include "render/Renderer.h"
#include "render/ViewState.h"
#include "scene/Scene.h"
#include "ui/ControlPanel.h"
#include "ui/DisplayListener.h"
#include "ui/ObserverController.h"
#include "ui/Picker.h"

#include <string>

// A aplicação interativa: liga a cena, a câmera, o renderizador, o painel de botões,
// o movimento do observador e o pick. Não conhece a janela (só o DisplayListener).
class Application : public DisplayListener {
public:
    // size: lado da imagem em pixels (a janela é quadrada). Mínimo: o painel precisa caber.
    explicit Application(int size = 500);

    // DisplayListener
    const Image& frame(const MoveInput& input, float seconds) override;
    void onKey(char key) override;
    void onClick(double mouseX, double mouseY, int windowWidth, int windowHeight) override;
    std::string title() const override;

    // Clique já em pixel da imagem: botão do painel ou pick da cena.
    void clickPixel(int px, int py);
    void apply(const PanelClick& click);

    ViewState& view() { return view_; }
    const std::string& selectedName() const { return selectedName_; }
    const std::string& lastPickText() const { return pickText_; }

private:
    static constexpr int kMovingStep = 3;  // resolução reduzida enquanto o observador anda
    static constexpr float kMaxFrameSeconds = 0.1f;
    static constexpr float kZoomStep = 1.25f;

    int size_;
    Scene scene_;
    ViewState view_;
    ObserverController observer_;
    Picker picker_;
    Image image_;
    bool dirty_ = true;
    bool lastWasCoarse_ = false;
    std::string selectedName_;
    std::string pickText_;
};
