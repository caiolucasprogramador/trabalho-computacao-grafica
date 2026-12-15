#pragma once

#include "lights/Light.h"
#include "materials/Material.h"
#include "materials/Texture.h"
#include "objects/Object.h"

#include <memory>
#include <string>
#include <vector>

// Parte da vila que cabe ao Arthur: o chão de pedras do pátio, as casas do fundo
// (14 e 71, z de 1 a 9) com o telhado de telhas, a escada que sobe até a casa 23
// (com o corrimão feito por cisalhamento), os bujões de gás (translação), o muro
// do fundo e as luzes da vila (ambiente, pontual, spot e direcional).
class CenarioArthur {
public:
    CenarioArthur();
    // objScale <= 0 ajusta o OBJ ao pátio do README (30 x 30); acima disso, é a escala fixa.
    explicit CenarioArthur(const std::string& objFilename, float objScale = 0.0f);

    const std::vector<std::unique_ptr<Object>>& objects() const { return objects_; }
    const std::vector<std::unique_ptr<Light>>& lights() const { return lights_; }
    std::vector<const Object*> objectPointers() const;
    std::vector<const Light*> lightPointers() const;

    // Nome de cada objeto, na mesma ordem de objects() (usado pelo pick).
    const std::vector<std::string>& objectNames() const { return names_; }

private:
    void add(std::unique_ptr<Object> object, const std::string& name);

    std::vector<std::unique_ptr<Texture>> textures_;
    std::vector<std::unique_ptr<Material>> materials_;
    // Modelos que só servem de base para um TransformedObject (não entram na cena).
    std::vector<std::unique_ptr<Object>> models_;
    std::vector<std::unique_ptr<Object>> objects_;
    std::vector<std::unique_ptr<Light>> lights_;
    std::vector<std::string> names_;
};
