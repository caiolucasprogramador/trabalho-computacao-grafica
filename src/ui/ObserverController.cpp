#include "ui/ObserverController.h"

#include <stdexcept>

namespace {

// Projeção no plano do chão (y = 0), normalizada. Nula se o vetor for vertical.
Vector3 flat(const Vector3& v) {
    const Vector3 horizontal(v.x, 0.0f, v.z);
    return horizontal.length() < 1e-4f ? Vector3(0.0f, 0.0f, 0.0f) : horizontal.normalized();
}

}  // namespace

ObserverController::ObserverController(float speed) : speed_(speed) {
    if (!(speed > 0.0f)) {
        throw std::invalid_argument("ObserverController: a velocidade deve ser positiva");
    }
}

bool ObserverController::update(Camera& camera, const MoveInput& input, float seconds) const {
    if (!input.any() || !(seconds > 0.0f)) {
        return false;
    }

    // "Para frente" é a visada no plano do chão. Olhando direto para baixo, ela é
    // vertical: aí vale o "para cima" da imagem.
    Vector3 forward = flat(-camera.w());
    if (forward.length() == 0.0f) {
        forward = flat(camera.v());
    }
    const Vector3 right = flat(camera.u());

    Vector3 direction(0.0f, 0.0f, 0.0f);
    if (input.forward) direction = direction + forward;
    if (input.backward) direction = direction - forward;
    if (input.right) direction = direction + right;
    if (input.left) direction = direction - right;
    if (input.up) direction = direction + Vector3(0.0f, 1.0f, 0.0f);
    if (input.down) direction = direction - Vector3(0.0f, 1.0f, 0.0f);

    if (direction.length() < 1e-6f) {
        return false;  // teclas opostas se anularam
    }
    Vector3 delta = direction.normalized() * (speed_ * seconds);

    // Não deixa o olho afundar no chão.
    const float lowest = kMinEyeHeight - camera.eye().y;
    if (delta.y < lowest) {
        delta.y = lowest;
    }
    if (delta.length() < 1e-9f) {
        return false;
    }
    camera.translate(delta);
    return true;
}
