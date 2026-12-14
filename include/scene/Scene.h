#pragma once

#include "lights/Light.h"
#include "objects/Object.h"
#include "scene/CenarioArthur.h"
#include "scene/CenarioCaio.h"

#include <string>
#include <vector>

// A vila inteira: junta os cenários de cada integrante em uma lista só de objetos.
//
// Cada cenário continua dono dos seus objetos (eles são guardados dentro do Scene);
// aqui só se reúnem os ponteiros. As luzes são as do Arthur (ambiente, pontual, spot e
// direcional) mais o poste do Caio. Cada cenário só deve trazer luzes locais; a luz
// ambiente e a direcional ficam só com o Arthur, para não serem somadas duas vezes.
//
// Para incluir o cenário do Iuri quando ele existir: guardar um CenarioIuri como
// membro, e em collect() chamar addObjects(iuri_.objectPointers(), nomes).
class Scene {
public:
    Scene();

    // Um Scene aponta para dentro de si mesmo, então não pode ser copiado.
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    const std::vector<const Object*>& objects() const { return objects_; }
    const std::vector<const Light*>& lights() const { return lights_; }

    // Nome de cada objeto, na mesma ordem de objects() (usado pelo pick).
    const std::vector<std::string>& names() const { return names_; }

private:
    void addObjects(const std::vector<const Object*>& objects,
                    const std::vector<std::string>& names);

    CenarioArthur arthur_;
    CenarioCaio caio_;
    std::vector<const Object*> objects_;
    std::vector<const Light*> lights_;
    std::vector<std::string> names_;
};
