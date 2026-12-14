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

    bool any() const { return forward || backward || left || right || up || down; }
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

    static constexpr float kMinEyeHeight = 1.5f;

private:
    float speed_;
};
