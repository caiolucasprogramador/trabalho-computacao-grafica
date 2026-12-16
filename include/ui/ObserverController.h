#pragma once

#include "camera/Camera.h"

// Teclas de movimento do observador que estão pressionadas neste instante.
struct MoveInput {
    bool forward = false;   // W
    bool backward = false;  // S
    bool left = false;      // A
    bool right = false;     // D
    bool up = false;        // Q
    bool down = false;      // E

    // Setas: giram a vista (sem Shift). Quem trata é a Application.
    bool turnLeft = false;
    bool turnRight = false;
    bool turnUp = false;
    bool turnDown = false;

    bool turning() const { return turnLeft || turnRight || turnUp || turnDown; }
    bool any() const {
        return forward || backward || left || right || up || down || turning();
    }
};

// Movimento do observador: W A S D andam e Q e E sobem e descem (README).
// Move Eye e At juntos, então a direção da visada não muda.
// Não depende de janela: recebe as teclas e o tempo decorrido.
class ObserverController {
public:
    // speed em unidades do mundo por segundo. Lança std::invalid_argument se não for positivo.
    explicit ObserverController(float speed = 14.0f);

    // Devolve true se a câmera se moveu.
    // - W/S andam no plano do chão, na direção para onde a câmera olha (sem subir
    //   ou descer quando ela olha para baixo); A/D andam para os lados.
    // - Q sobe e E desce. O olho nunca fica abaixo de kMinEyeHeight (acima do chão, y = 1).
    // - Duas teclas ao mesmo tempo não deixam o movimento mais rápido na diagonal.
    bool update(Camera& camera, const MoveInput& input, float seconds) const;

    // Gira a visada sem sair do lugar (mouse look): yaw > 0 vira para a direita e
    // pitch > 0 olha para cima, ambos em radianos. O olho (Eye) não muda; só o ponto
    // At. O ângulo para cima/baixo fica entre -kMaxPitch e +kMaxPitch, para a
    // câmera nunca virar de ponta-cabeça. Devolve true se a câmera mudou.
    static bool look(Camera& camera, float yaw, float pitch);

    static constexpr float kMinEyeHeight = 1.5f;
    static constexpr float kMaxPitch = 1.4835f;  // 85 graus

private:
    float speed_;
};
