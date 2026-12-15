#pragma once

#include "materials/Material.h"
#include "materials/Texture.h"
#include "objects/Object.h"

#include <string>
#include <vector>

// Parte da vila que cabe ao Iuri: o lado esquerdo do pátio (x de 1 a 9).
//   - Casa 23: o sobrado vinho do fundo, com a porta no andar de cima
//     (a escada que sobe até ela é do Arthur) e telhado de zinco;
//   - o muro amarelo em L, com tijolos aparecendo no reboco e uma torneira;
//   - o tanque de lavar roupa, encostado na casa 14;
//   - o barril (feito com ESCALA: um cilindro de raio 1 e altura 1 esticado)
//     e a bola.
//
// Regras do README: primeiro octante, y para cima, chão em y = 1.
// Lê as texturas de assets/textures (ver TexturePath.h).
//
// O cenário é dono de tudo o que cria (texturas, materiais e objetos):
// cria com new no construtor e apaga com delete no destrutor.
// Por isso não pode ser copiado (a cópia apagaria as mesmas coisas duas vezes).
class CenarioIuri {
public:
    // Dá erro (std::runtime_error) se alguma textura não for encontrada.
    CenarioIuri();
    ~CenarioIuri();

    CenarioIuri(const CenarioIuri&) = delete;
    CenarioIuri& operator=(const CenarioIuri&) = delete;

    // Objetos que vão para a cena, e o nome de cada um (usado pelo pick).
    int objectCount() const { return (int)objects_.size(); }
    const Object* object(int i) const { return objects_[i]; }
    const std::string& name(int i) const { return names_[i]; }

private:
    void build();
    void clear();

    // Guardam o que foi criado com new, para o delete no final.
    Texture* addTexture(Texture* texture);
    const Material* addMaterial(const Material& material);
    void add(Object* object, const std::string& name);  // entra na cena
    Object* addModel(Object* model);  // só serve de base para um TransformedObject

    std::vector<Texture*> textures_;
    std::vector<Material*> materials_;
    std::vector<Object*> models_;
    std::vector<Object*> objects_;
    std::vector<std::string> names_;
};
