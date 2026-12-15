#pragma once

#include "core/Vector3.h"
#include "lights/Light.h"
#include "materials/Material.h"
#include "materials/Texture.h"
#include "objects/Object.h"

#include <memory>
#include <string>
#include <vector>

// Parte da vila que cabe ao Caio: a casa 72 (direita, x de 23 a 31) com a janela
// espelhada, o portão de madeira do corredor de entrada (a segunda folha é o
// espelho da primeira), os caixotes (rotação em y), os vasos (cones), o balde
// caído (rotação por quatérnio), a árvore do quintal e o muro desse lado.
// Segue as regras do README: primeiro octante, y para cima, chão em y = 1 e
// nada fora de x e z de 1 a 31.
//
// Traz um poste de luz próprio, perto da casa 72, para a frente dela não ficar
// no escuro.
class CenarioCaio {
public:
    CenarioCaio();

    const std::vector<std::unique_ptr<Object>>& objects() const { return objects_; }
    std::vector<const Object*> objectPointers() const;

    const std::vector<std::unique_ptr<Light>>& lights() const { return lights_; }
    std::vector<const Light*> lightPointers() const;

    // Nome de cada objeto, na mesma ordem de objects() (usado pelo pick).
    const std::vector<std::string>& objectNames() const { return names_; }

    // Par "original -> espelho" (posições em objects()) e a normal do plano do
    // espelho. A Scene usa isso para o espelho acompanhar o original quando a
    // interface move o original.
    struct MirrorLink {
        int original;
        int mirror;
        Vector3 planeNormal;
    };
    const std::vector<MirrorLink>& mirrorLinks() const { return mirrorLinks_; }

private:
    void add(std::unique_ptr<Object> object, const std::string& name);
    void linkMirror(int original, int mirror, const Vector3& planeNormal);
    const Material* keep(const Material& material);
    const Texture* loadTexture(const std::string& file);

    std::vector<std::unique_ptr<Texture>> textures_;
    std::vector<std::unique_ptr<Material>> materials_;
    // Modelos que só servem de base para um TransformedObject (não entram na cena).
    std::vector<std::unique_ptr<Object>> models_;
    std::vector<std::unique_ptr<Object>> objects_;
    std::vector<std::unique_ptr<Light>> lights_;
    std::vector<std::string> names_;
    std::vector<MirrorLink> mirrorLinks_;
};
