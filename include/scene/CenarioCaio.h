#pragma once

#include "lights/Light.h"
#include "materials/Material.h"
#include "materials/Texture.h"
#include "objects/Object.h"

#include <memory>
#include <string>
#include <vector>

// Parte da vila que cabe ao Caio: casa da direita (x de 23 a 31), muro desse lado,
// portão e árvore. Segue as regras do README: primeiro octante, y para cima,
// chão em y = 1 e nada fora de x e z de 1 a 31.
//
// Traz um poste de luz próprio, perto do portão, para a casa e o portão não ficarem
// no escuro (as luzes do cenário do Arthur foram posicionadas para a casa do fundo).
class CenarioCaio {
public:
    CenarioCaio();

    const std::vector<std::unique_ptr<Object>>& objects() const { return objects_; }
    std::vector<const Object*> objectPointers() const;

    const std::vector<std::unique_ptr<Light>>& lights() const { return lights_; }
    std::vector<const Light*> lightPointers() const;

    // Nome de cada objeto, na mesma ordem de objects() (usado pelo pick).
    const std::vector<std::string>& objectNames() const { return names_; }

private:
    std::vector<std::unique_ptr<Texture>> textures_;
    std::vector<std::unique_ptr<Material>> materials_;
    std::vector<std::unique_ptr<Object>> objects_;
    std::vector<std::unique_ptr<Light>> lights_;
    std::vector<std::string> names_;
};
