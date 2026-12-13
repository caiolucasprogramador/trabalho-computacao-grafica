#pragma once

#include "core/Ray.h"
#include "core/Vector3.h"

// Janela no plano de projeção, em coordenadas da câmera (item 2.2.2).
struct Window {
    float xmin;
    float xmax;
    float ymin;
    float ymax;
};

class Camera {
public:
    // Lança std::invalid_argument se algum parâmetro for inválido.
    Camera(const Vector3& eye, const Vector3& at, const Vector3& up,
           float focalDistance, const Window& window);

    // 2.1: posição, ponto de visada e orientação.
    // Up é um ponto-direção: não precisa ser unitário nem perpendicular à visada,
    // mas não pode ser paralelo a ela.
    void lookAt(const Vector3& eye, const Vector3& at, const Vector3& up);

    // 2.2.1: distância do Eye até o plano de projeção (d > 0).
    void setFocalDistance(float d);

    // 2.2.2: exige xmin < xmax e ymin < ymax.
    void setWindow(const Window& window);

    // 3.1.1: escala a janela em torno do próprio centro.
    // factor > 1 aproxima (zoom in), 0 < factor < 1 afasta (zoom out).
    // O efeito é cumulativo. Exige factor > 0.
    void zoom(float factor);

    // Raio que sai do Eye e passa pelo centro do pixel (px, py).
    // O pixel (0, 0) é o canto superior esquerdo da imagem.
    Ray generateRay(int px, int py, int width, int height) const;

    const Vector3& eye() const { return eye_; }
    const Vector3& at() const { return at_; }
    const Vector3& up() const { return up_; }
    float focalDistance() const { return focalDistance_; }
    const Window& window() const { return window_; }

    // Base ortonormal da câmera: u para a direita, v para cima,
    // w para trás (a câmera olha na direção -w).
    const Vector3& u() const { return u_; }
    const Vector3& v() const { return v_; }
    const Vector3& w() const { return w_; }

private:
    Vector3 eye_;
    Vector3 at_;
    Vector3 up_;
    Vector3 u_;
    Vector3 v_;
    Vector3 w_;
    float focalDistance_;
    Window window_;
};
