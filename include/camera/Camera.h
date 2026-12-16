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

// Tipo de projeção da câmera.
// Perspective: todos os raios saem do Eye (item 3.1).
// Orthographic: raios paralelos à visada, saindo de pontos da janela (item 3.2).
// Oblique: raios paralelos entre si, mas inclinados em relação à visada (item 3.3).
enum class Projection {
    Perspective,
    Orthographic,
    Oblique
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

    // 3.2: escolhe entre perspectiva (padrão) e ortográfica.
    // Na ortográfica a janela é medida em unidades do mundo e a distância focal é ignorada.
    void setProjection(Projection projection) { projection_ = projection; }

    // 3.3: ativa a projeção oblíqua. O plano que passa por At, perpendicular à
    // visada, é o plano de referência: o que está nele aparece sem distorção e sem
    // deslocamento. A profundidade (a distância a esse plano) aparece como uma reta
    // inclinada, para trás ou para frente dele.
    //   angleRadians: ângulo da reta de profundidade na imagem (0 = para a direita,
    //                 pi/2 = para cima). Costuma ser 45 graus.
    //   depthScale:   quanto a profundidade é reduzida: 1 = cavaleira, 0,5 = cabinet.
    // Exige depthScale > 0. Na oblíqua a janela é medida em unidades do mundo.
    void setOblique(float angleRadians, float depthScale);
    void setCavalier(float angleRadians = 0.7853982f) { setOblique(angleRadians, 1.0f); }
    void setCabinet(float angleRadians = 0.7853982f) { setOblique(angleRadians, 0.5f); }

    // Move Eye e At juntos, sem mudar a direção da visada (movimento do observador).
    void translate(const Vector3& delta);

    // 3.1.1: escala a janela em torno do próprio centro.
    // factor > 1 aproxima (zoom in), 0 < factor < 1 afasta (zoom out).
    // O efeito é cumulativo. Exige factor > 0.
    void zoom(float factor);

    // Raio que passa pelo centro do pixel (px, py).
    // Perspectiva: sai do Eye. Ortográfica: sai do ponto da janela, na direção -w.
    // O pixel (0, 0) é o canto superior esquerdo da imagem.
    // Lança std::invalid_argument se width ou height não forem positivos.
    Ray generateRay(int px, int py, int width, int height) const;

    // O caminho contrário do generateRay: em que lugar da imagem aparece o ponto p
    // do mundo. px e py saem em pixels e podem ter fração (o centro do pixel (0, 0)
    // é (0,5; 0,5)); podem cair fora da imagem. Devolve false se o ponto estiver
    // atrás da câmera (aí ele não aparece). Usado para marcar as luzes na cena.
    bool projectPoint(const Vector3& p, int width, int height, float& px, float& py) const;

    const Vector3& eye() const { return eye_; }
    const Vector3& at() const { return at_; }
    const Vector3& up() const { return up_; }
    float focalDistance() const { return focalDistance_; }
    Projection projection() const { return projection_; }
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
    Projection projection_ = Projection::Perspective;
    float viewDistance_ = 1.0f;  // distância entre Eye e At
    float obliqueAngle_ = 0.7853982f;
    float obliqueScale_ = 0.5f;
};
