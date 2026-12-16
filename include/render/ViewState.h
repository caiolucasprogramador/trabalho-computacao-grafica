#pragma once

#include "camera/Camera.h"

#include <string>

// Modos de visualização da vila (a mesma lista serve ao comando "render" e à janela).
enum class ViewMode {
    Perspective,   // 3.1  perspectiva, mantém a posição atual da câmera
    Orthographic,  // 3.2  ortográfica, mantém a posição atual da câmera
    Cavalier,      // 3.3  oblíqua cavaleira, vista de frente
    Cabinet,       // 3.3  oblíqua cabinet, vista de frente
    OnePoint,      // 3.1.2 perspectiva com 1 ponto de fuga
    TwoPoint,      // 3.1.2 perspectiva com 2 pontos de fuga
    ThreePoint,    // 3.1.2 perspectiva com 3 pontos de fuga
    TopDown        // planta: ortográfica vista de cima
};

// Câmera da aplicação + modo + zoom. Não depende de janela nem de OpenGL.
//
// Nas projeções de raios paralelos (ortográfica e oblíquas) a janela é medida em
// unidades do mundo; aqui ela é escolhida para mostrar a mesma área que a
// perspectiva mostraria no plano de At, então trocar de modo não "pula" a imagem.
class ViewState {
public:
    // Começa em perspectiva, numa vista geral do pátio.
    ViewState();

    // Troca o modo. Os modos de vista fixa (cavaleira, cabinet, 1, 2 e 3 pontos e
    // planta) reposicionam a câmera; perspectiva e ortográfica mantêm a posição atual.
    // O zoom atual é mantido.
    void setMode(ViewMode mode);

    // Volta à vista inicial: perspectiva, câmera geral do pátio e zoom 1x.
    void reset();

    // Zoom cumulativo: factor > 1 aproxima, 0 < factor < 1 afasta (ver Camera::zoom).
    void zoom(float factor);

    ViewMode mode() const { return mode_; }
    float zoomLevel() const { return zoomLevel_; }
    Camera& camera() { return camera_; }
    const Camera& camera() const { return camera_; }

    // Nome do modo em português, para a interface e o título da janela.
    static const char* name(ViewMode mode);
    // Interpreta o nome usado na linha de comando ("perspectiva", "1ponto", ...).
    // Devolve false se o texto não for um modo.
    static bool parse(const std::string& text, ViewMode& mode);

private:
    void applyWindow();

    Camera camera_;
    ViewMode mode_ = ViewMode::Perspective;
    float zoomLevel_ = 1.0f;
};
