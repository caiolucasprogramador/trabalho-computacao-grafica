#pragma once

#include "render/Renderer.h"
#include "render/ViewState.h"
#include "scene/Scene.h"
#include "ui/ControlPanel.h"
#include "ui/DisplayListener.h"
#include "ui/EditPanel.h"
#include "ui/ObserverController.h"
#include "ui/Picker.h"
#include "transform/Matrix4.h"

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
    void onLook(double dx, double dy) override;
    void onScroll(double amount) override;
    void onHover(double mouseX, double mouseY, int windowWidth, int windowHeight) override;
    bool wantsText() const override { return focus_ >= 0; }
    std::string title() const override;

    // Clique já em pixel do quadro: botão do painel de cima, pick da cena ou
    // botão do painel de edição (à direita da cena).
    void clickPixel(int px, int py);
    // Arrasto já em pixel do quadro: se o clique começou numa barra de cor,
    // o valor dela acompanha o mouse.
    void dragPixel(int px, int py);
    // Mouse já em pixel do quadro, sem botão apertado: destaca o botão de cima sob o mouse
    // e mostra na barra de status o que ele faz.
    void hoverPixel(int px, int py);
    // Gira a vista (botão direito + arrastar), com dx e dy em pixels.
    void look(double dx, double dy);
    // Zoom pela roda do mouse: cada "clique" da roda vale um passo do botão de zoom.
    void scroll(double amount);

    // Grava a cena (sem painéis, em qualidade total) no próximo "captura_NNN.ppm"
    // livre dentro de folder (vazio = pasta atual). Devolve o caminho gravado, ou
    // vazio se não conseguiu gravar.
    std::string saveImage(const std::string& folder = "");

    // Texto mostrado agora na barra de status (a mensagem passageira, a explicação do
    // botão sob o mouse ou a posição da câmera).
    std::string statusText() const;
    int hoveredButton() const { return hover_; }

    void apply(const PanelClick& click);
    // Volta a cena ao começo: todas as peças no lugar de origem (sem giro, escala nem
    // cisalhamento) e com a cor original. A câmera e a seleção não mudam.
    void resetScene();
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

    // A aba aberta no painel de edição (mover, girar, escalar, cisalhar, espelho,
    // cor, câmera, luzes ou ajuda).
    EditTab tab() const { return tab_; }
    void setTab(EditTab tab);
    // O texto dos campos da aba (o que foi digitado ou o valor inicial).
    const std::vector<std::string>& fieldTexts(EditTab tab) const {
        return fieldTexts_[static_cast<int>(tab)];
    }
    // Campo em que se está digitando (-1 = nenhum).
    int focusedField() const { return focus_; }
    // Centro do que está sendo editado agora (o centro da caixa que envolve as peças).
    // Sem seleção, devolve (0, 0, 0).
    Vector3 selectionCenter() const;
    // O ponto clicado no objeto selecionado, onde ele está agora (acompanha o
    // objeto quando ele anda, gira, escala ou cisalha). Sem seleção, (0, 0, 0).
    Vector3 pickPoint() const;
    // A luz escolhida na aba LUZES (-1 = a cena não tem luzes).
    int selectedLight() const { return light_; }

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
    // Uma tecla digitada num campo de texto (dígitos, '.', '-', '\b', '\n', '\t', 27).
    void typeKey(char key);
    // Lê um número de um campo de texto; false se estiver vazio ou mal escrito.
    static bool parseNumber(const std::string& text, float& value);
    // Aplica uma rotação, escala, cisalhamento ou reflexão em todas as peças editadas,
    // em torno do ponto pivot. false (com aviso na barra de status) se não tiver inversa.
    bool applyLinearToEdited(const Matrix4& transform, const Vector3& pivot,
                             const std::string& what);
    // Lê o ponto fixo da aba (os três campos de EditPanel::pivotField). Campos vazios
    // = o centro do objeto. false se algum campo estiver mal escrito.
    bool readPivot(EditTab tab, Vector3& pivot) const;
    // Espelha as peças editadas no plano digitado na aba ESPELHO: o próprio objeto
    // (copy = false) ou uma cópia nova (copy = true).
    void mirrorEdited(bool copy);
    // Aba CÂMERA: os valores atuais em texto (Eye, At, Up, d e janela) e aplicar os digitados.
    std::vector<std::string> cameraTexts() const;
    void applyCamera();
    // Aba LUZES: os valores atuais da luz i em texto, escolher a luz e aplicar os digitados.
    std::vector<std::string> lightTexts(int i) const;
    void selectLight(int i);
    void applyLight();
    // Registra de novo no pick todos os objetos da cena (depois de apagar as cópias).
    void rebuildPicker();
    // Aplica o que a aba aberta pede (usado pela tecla Enter).
    void applyCurrentTab();
    // Escurece a faixa de baixo da cena e escreve nela o statusText().
    void drawStatusBar(Image& cena) const;
    // Na página LUZES: um círculo com o nome em cima de cada luz que tem posição
    // (e, no spot, um traço para onde ele aponta).
    void drawLightMarkers(Image& cena) const;
    // Mostra uma mensagem na barra de status por alguns segundos.
    void showToast(const std::string& text);

    static constexpr int kMovingStep = 3;  // resolução reduzida enquanto o observador anda
    static constexpr float kMaxFrameSeconds = 0.1f;
    static constexpr float kZoomStep = 1.25f;
    static constexpr float kLookSensitivity = 0.0045f;  // radianos por pixel arrastado
    static constexpr float kToastSeconds = 2.5f;
    static constexpr float kTurnSpeed = 1.3f;  // radianos por segundo, nas setas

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
    bool lookingNow_ = false;    // a vista está sendo girada neste quadro (render rápido)
    int hover_ = -1;             // botão de cima sob o mouse (-1 = nenhum)
    std::string toast_;          // mensagem passageira da barra de status
    float toastSeconds_ = 0.0f;  // quanto tempo ainda falta para ela sumir
    std::string selectedName_;
    std::string pickText_;

    // Seleção (pick) e edição.
    int selected_ = -1;
    PickResult pick_;
    Vector3 pickLocal_;     // ponto clicado, no espaço do objeto original (ver EditableObject::toLocal)
    float moveStep_ = 0.5f;
    bool wholeObject_ = true;  // editar o objeto inteiro (true) ou só a peça (false)
    Color chosenColor_;        // a cor das barras R, G, B
    // Abas do painel de edição e os campos de texto de cada uma.
    EditTab tab_ = EditTab::Move;
    EditTab objectTab_ = EditTab::Move;  // a última aba do objeto (o botão OBJETO volta para ela)
    bool cameraEdited_ = false;  // os campos da câmera têm texto digitado (senão mostram a câmera atual)
    bool lightEdited_ = false;   // o mesmo para os campos da luz escolhida
    int light_ = -1;             // a luz escolhida na aba LUZES
    std::vector<std::string> fieldTexts_[kEditTabCount];
    int focus_ = -1;           // campo em que se digita (-1 = nenhum)
    bool fresh_ = false;       // o campo acabou de ser aberto: a primeira tecla troca o texto
    bool moveEdited_ = false;  // a posição digitada (aba Mover) vale no lugar da posição atual
    int draggingChannel_ = -1; // barra que está sendo arrastada (0 = R, 1 = G, 2 = B; -1 = nenhuma)
};
