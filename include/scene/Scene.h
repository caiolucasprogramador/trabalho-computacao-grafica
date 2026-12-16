#pragma once

#include "lights/AmbientLight.h"
#include "lights/DirectionalLight.h"
#include "lights/Light.h"
#include "lights/LightKind.h"
#include "lights/PointLight.h"
#include "lights/SpotLight.h"
#include "objects/Object.h"
#include "scene/CenarioArthur.h"
#include "scene/CenarioCaio.h"
#include "scene/CenarioIuri.h"
#include "scene/EditableObject.h"
#include "transform/TransformedObject.h"

#include <string>
#include <vector>

// A vila inteira: junta os cenários de cada integrante em uma lista só de objetos
// (Arthur, Iuri e Caio, nessa ordem).
//
// Cada cenário continua dono dos seus objetos. A Scene embrulha cada um deles em
// um EditableObject, para a interface poder mover e pintar qualquer objeto; é a
// lista dos embrulhos que o Renderer e o pick usam. Os espelhos do Caio ficam
// ligados aos originais (mover o original move o espelho, refletido).
//
// As luzes são as do Arthur (ambiente, pontual, spot e direcional) mais o poste do
// Caio. Cada cenário só deve trazer luzes locais; a luz ambiente e a direcional
// ficam só com o Arthur, para não serem somadas duas vezes.
class Scene {
public:
    Scene();
    ~Scene();

    // Um Scene aponta para dentro de si mesmo, então não pode ser copiado.
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    // Os objetos da cena (os embrulhos editáveis), usados no ray casting e no pick.
    const std::vector<const Object*>& objects() const { return objects_; }
    const std::vector<const Light*>& lights() const { return lights_; }

    // Nome de cada objeto, na mesma ordem de objects() (usado pelo pick).
    const std::vector<std::string>& names() const { return names_; }

    // Os objetos de verdade, sem o embrulho (para os testes verem o tipo de cada um).
    const std::vector<const Object*>& originalObjects() const { return originals_; }

    // O embrulho do objeto i (mesma ordem de objects()), para mover e pintar.
    int objectCount() const { return static_cast<int>(editables_.size()); }
    EditableObject& editable(int i) { return *editables_[i]; }
    const EditableObject& editable(int i) const { return *editables_[i]; }

    // Posição em objects() de um objeto, ou -1 se ele não for desta cena.
    int indexOf(const Object* object) const;

    // Objeto inteiro: as peças com o mesmo começo de nome (o texto antes do
    // primeiro ":" e antes do primeiro " (" ). Ex.: "Barril (escala ...)",
    // "Barril: aro de baixo" e "Barril: aro de cima" formam o grupo "Barril".
    static std::string groupName(const std::string& name);
    // Posições em objects() de todas as peças do grupo do objeto i (inclui o i).
    std::vector<int> groupOf(int i) const;

    // ------------------------------------------------------------ cópias espelhadas
    // Cria a cópia espelhada do objeto i no plano que passa por planePoint com a
    // normal planeNormal. A cópia é um objeto novo da cena (entra no fim de
    // objects()), com o nome "Cópia espelhada <number>: <nome do objeto i>".
    // Ela SEGUE o objeto i: se ele andar, girar ou mudar de cor, a cópia faz o
    // mesmo, refletida. E pode ser editada como qualquer outro objeto.
    // Devolve a posição da cópia. Erro (std::invalid_argument) se a normal for nula.
    int addMirrorCopy(int i, const Vector3& planePoint, const Vector3& planeNormal, int number);
    // Um número novo para as cópias (1, 2, 3, ...): as peças de uma mesma cópia
    // usam o mesmo número, e assim formam um grupo (objeto inteiro).
    int newCopyNumber();
    // true se o objeto i é uma cópia criada pela interface.
    bool isCopy(int i) const { return i >= baseCount_; }
    // Apaga todas as cópias (usado pelo RESET da cena).
    void removeCopies();

    // ------------------------------------------------------------ luzes editáveis
    int lightCount() const { return static_cast<int>(editableLights_.size()); }
    LightKind lightKind(int i) const { return lightKinds_[i]; }
    // Nome da luz para o painel ("LUMINÁRIA") e um nome curto para o botão ("LUMIN.").
    const std::string& lightName(int i) const { return lightNames_[i]; }
    const std::string& lightShortName(int i) const { return lightShortNames_[i]; }
    // O que a luz é no cenário e onde ela fica (uma frase; pode ser vazia).
    const std::string& lightAbout(int i) const { return lightAbouts_[i]; }
    // Onde a luz fica, para marcá-la na imagem: false se ela não tem posição
    // (ambiente e direcional).
    bool lightPosition(int i, Vector3& position) const;
    // A luz i do tipo pedido, ou nullptr se ela for de outro tipo.
    AmbientLight* ambientLight(int i);
    DirectionalLight* directionalLight(int i);
    PointLight* pointLight(int i);
    SpotLight* spotLight(int i);
    const AmbientLight* ambientLight(int i) const;
    const DirectionalLight* directionalLight(int i) const;
    const PointLight* pointLight(int i) const;
    const SpotLight* spotLight(int i) const;
    // Volta todas as luzes aos valores do começo.
    void resetLights();

private:
    void addObjects(const std::vector<const Object*>& objects,
                    const std::vector<std::string>& names);
    void clear();

    CenarioArthur arthur_;
    CenarioIuri iuri_;
    CenarioCaio caio_;
    std::vector<const Object*> originals_;
    std::vector<EditableObject*> editables_;  // dono (new no construtor, delete no clear)
    std::vector<const Object*> objects_;
    std::vector<const Light*> lights_;
    std::vector<std::string> names_;

    // Cópias espelhadas: os objetos com posição >= baseCount_ são cópias.
    int baseCount_ = 0;
    int copyNumber_ = 0;
    std::vector<TransformedObject*> copyModels_;  // dono: o objeto refletido de cada cópia

    // Luzes: os mesmos endereços de lights_, mas sem const, para a interface mexer.
    // Guardamos também o tipo, os nomes e os valores do começo (para o reset).
    struct LightStart {
        Color intensity;
        Vector3 position;
        Vector3 direction;
        float inner = 0.0f;
        float outer = 0.0f;
    };
    std::vector<Light*> editableLights_;
    std::vector<LightKind> lightKinds_;
    std::vector<std::string> lightNames_;
    std::vector<std::string> lightShortNames_;
    std::vector<std::string> lightAbouts_;
    std::vector<LightStart> lightStart_;
    void setupLights();
};
