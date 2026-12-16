#pragma once

// Os quatro tipos de luz da cena (a interface usa para saber o que mostrar).
enum class LightKind {
    Ambient,      // só intensidade
    Directional,  // intensidade e direção (do ponto até a luz)
    Point,        // intensidade e posição
    Spot          // intensidade, posição, direção e os dois ângulos do cone
};
