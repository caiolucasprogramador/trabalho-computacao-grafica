#include "scene/Scene.h"

#include <stdexcept>
#include <string>

Scene::Scene() {
    // 1) Junta os objetos de verdade dos três cenários.
    addObjects(arthur_.objectPointers(), arthur_.objectNames());

    std::vector<const Object*> iuriObjects;
    std::vector<std::string> iuriNames;
    for (int i = 0; i < iuri_.objectCount(); ++i) {
        iuriObjects.push_back(iuri_.object(i));
        iuriNames.push_back(iuri_.name(i));
    }
    addObjects(iuriObjects, iuriNames);

    // Os objetos do Caio começam nesta posição da lista (para achar os espelhos).
    const int inicioCaio = static_cast<int>(originals_.size());
    addObjects(caio_.objectPointers(), caio_.objectNames());

    lights_ = arthur_.lightPointers();
    const std::vector<const Light*> caioLights = caio_.lightPointers();
    lights_.insert(lights_.end(), caioLights.begin(), caioLights.end());
    setupLights();

    // 2) Embrulha cada objeto em um EditableObject. Se faltar memória no meio,
    //    apaga os que já foram criados antes de repassar o erro.
    try {
        for (int i = 0; i < static_cast<int>(originals_.size()); ++i) {
            editables_.push_back(new EditableObject(originals_[i]));
            objects_.push_back(editables_[i]);
        }

        // 3) Liga cada espelho ao seu original.
        const std::vector<CenarioCaio::MirrorLink>& links = caio_.mirrorLinks();
        for (int i = 0; i < static_cast<int>(links.size()); ++i) {
            EditableObject* original = editables_[inicioCaio + links[i].original];
            EditableObject* espelho = editables_[inicioCaio + links[i].mirror];
            espelho->followMirror(original, links[i].planeNormal);
        }
    } catch (...) {
        clear();
        throw;
    }
    baseCount_ = static_cast<int>(editables_.size());
}

Scene::~Scene() {
    clear();
}

void Scene::clear() {
    for (int i = 0; i < static_cast<int>(editables_.size()); ++i) {
        delete editables_[i];
    }
    editables_.clear();
    objects_.clear();
    for (int i = 0; i < static_cast<int>(copyModels_.size()); ++i) {
        delete copyModels_[i];
    }
    copyModels_.clear();
}

int Scene::indexOf(const Object* object) const {
    for (int i = 0; i < static_cast<int>(objects_.size()); ++i) {
        if (objects_[i] == object) {
            return i;
        }
    }
    return -1;
}

std::string Scene::groupName(const std::string& name) {
    std::string grupo = name;
    // Corta no primeiro ":" (ex.: "Casa 23: porta" -> "Casa 23").
    std::size_t doisPontos = grupo.find(':');
    if (doisPontos != std::string::npos) {
        grupo = grupo.substr(0, doisPontos);
    }
    // Corta no primeiro " (" (ex.: "Bujão de gás 1 (translação)" -> "Bujão de gás 1").
    std::size_t parenteses = grupo.find(" (");
    if (parenteses != std::string::npos) {
        grupo = grupo.substr(0, parenteses);
    }
    return grupo;
}

std::vector<int> Scene::groupOf(int i) const {
    std::vector<int> grupo;
    const std::string nome = groupName(names_[i]);
    for (int k = 0; k < static_cast<int>(names_.size()); ++k) {
        if (groupName(names_[k]) == nome) {
            grupo.push_back(k);
        }
    }
    return grupo;
}

void Scene::addObjects(const std::vector<const Object*>& objects,
                       const std::vector<std::string>& names) {
    originals_.insert(originals_.end(), objects.begin(), objects.end());
    names_.insert(names_.end(), names.begin(), names.end());
}

// --------------------------------------------------------------------- cópias espelhadas

int Scene::newCopyNumber() {
    copyNumber_ = copyNumber_ + 1;
    return copyNumber_;
}

int Scene::addMirrorCopy(int i, const Vector3& planePoint, const Vector3& planeNormal,
                         int number) {
    if (planeNormal.length() < 1e-6f) {
        throw std::invalid_argument("Scene: a normal do plano do espelho não pode ser nula");
    }
    // A cópia é o objeto i (o embrulho, com tudo o que a interface já fez nele)
    // visto através da matriz de reflexão R no plano (P0, n):
    //     R(p) = p - 2 ((p - P0) . n) n
    // O TransformedObject faz isso no raio: leva o raio por R^-1 (que é a própria
    // R, porque refletir duas vezes volta ao lugar) e chama o intersect do objeto i.
    // Por isso a cópia segue o original: ela não guarda uma foto dele.
    TransformedObject* refletido =
        new TransformedObject(*editables_[i], Matrix4::reflection(planePoint, planeNormal));
    EditableObject* copia = nullptr;
    try {
        copia = new EditableObject(refletido);
    } catch (...) {
        delete refletido;
        throw;
    }
    copyModels_.push_back(refletido);
    editables_.push_back(copia);
    objects_.push_back(copia);
    originals_.push_back(refletido);
    names_.push_back("Cópia espelhada " + std::to_string(number) + ": " + names_[i]);
    return static_cast<int>(editables_.size()) - 1;
}

void Scene::removeCopies() {
    // As cópias estão no fim das listas: apaga de trás para frente.
    while (static_cast<int>(editables_.size()) > baseCount_) {
        delete editables_.back();
        editables_.pop_back();
        objects_.pop_back();
        originals_.pop_back();
        names_.pop_back();
    }
    for (int i = 0; i < static_cast<int>(copyModels_.size()); ++i) {
        delete copyModels_[i];
    }
    copyModels_.clear();
    copyNumber_ = 0;
}

// --------------------------------------------------------------------- luzes editáveis

void Scene::setupLights() {
    // Os endereços sem const: o unique_ptr do cenário entrega um Light* comum.
    for (int i = 0; i < static_cast<int>(arthur_.lights().size()); ++i) {
        editableLights_.push_back(arthur_.lights()[i].get());
    }
    for (int i = 0; i < static_cast<int>(caio_.lights().size()); ++i) {
        editableLights_.push_back(caio_.lights()[i].get());
    }

    // O tipo de cada luz: dynamic_cast devolve nullptr se a luz não for daquele tipo.
    int quantos[4] = {0, 0, 0, 0};
    for (int i = 0; i < static_cast<int>(editableLights_.size()); ++i) {
        LightKind tipo = LightKind::Ambient;
        if (dynamic_cast<DirectionalLight*>(editableLights_[i]) != nullptr) {
            tipo = LightKind::Directional;
        } else if (dynamic_cast<SpotLight*>(editableLights_[i]) != nullptr) {
            tipo = LightKind::Spot;
        } else if (dynamic_cast<PointLight*>(editableLights_[i]) != nullptr) {
            tipo = LightKind::Point;
        }
        lightKinds_.push_back(tipo);
        quantos[static_cast<int>(tipo)] = quantos[static_cast<int>(tipo)] + 1;
    }

    // Nomes: "PONTUAL 1", "PONTUAL 2"... (o número só aparece se houver mais de uma).
    const char* nomes[4] = {"AMBIENTE", "DIRECIONAL", "PONTUAL", "SPOT"};
    const char* curtos[4] = {"AMB", "DIR", "PONT", "SPOT"};
    int contador[4] = {0, 0, 0, 0};
    for (int i = 0; i < static_cast<int>(lightKinds_.size()); ++i) {
        const int k = static_cast<int>(lightKinds_[i]);
        contador[k] = contador[k] + 1;
        std::string nome = nomes[k];
        std::string curto = curtos[k];
        if (quantos[k] > 1) {
            nome += " " + std::to_string(contador[k]);
            curto += " " + std::to_string(contador[k]);
        }
        lightNames_.push_back(nome);
        lightShortNames_.push_back(curto);
        lightAbouts_.push_back("");
    }

    // O que cada luz é no cenário, na mesma ordem em que o CenarioArthur (4 luzes)
    // e o CenarioCaio (1 luz) criam as luzes. Se essa ordem mudar (outro número de
    // luzes ou outro tipo), ficam os nomes genéricos de cima.
    const int quantasNaTabela = 5;
    const LightKind tiposDaTabela[quantasNaTabela] = {LightKind::Ambient, LightKind::Directional,
                                                      LightKind::Point, LightKind::Spot,
                                                      LightKind::Point};
    const char* nomesDaTabela[quantasNaTabela] = {"AMBIENTE", "SOL", "LUZ DO PÁTIO",
                                                  "LUMINÁRIA", "POSTE"};
    const char* curtosDaTabela[quantasNaTabela] = {"AMB", "SOL", "PÁTIO", "LUMIN.", "POSTE"};
    const char* sobreDaTabela[quantasNaTabela] = {
        "NÃO TEM LUGAR NEM DIREÇÃO: VEM DE TODA PARTE E CLAREIA O QUE ESTÁ NA SOMBRA.",
        "O SOL: VEM DO ALTO, DA FRENTE DA VILA E UM POUCO DA ESQUERDA. NÃO TEM "
        "POSIÇÃO, SÓ DIREÇÃO (RAIOS PARALELOS).",
        "LÂMPADA INVISÍVEL BEM ALTA (Y = 11) SOBRE O MEIO DO PÁTIO. CLAREIA O MURO "
        "AMARELO E A FRENTE DA CASA 72.",
        "A LUMINÁRIA EM FORMA DE CONE PRESA NA PAREDE DAS CASAS 14 E 71, APONTANDO "
        "PARA AS PORTAS.",
        "A LÂMPADA DO POSTE NA FRENTE DO PÁTIO, AO LADO DA CASA 72 (EMBAIXO DA "
        "CÚPULA DE CONE)."};
    bool bate = static_cast<int>(lightKinds_.size()) == quantasNaTabela;
    for (int i = 0; bate && i < quantasNaTabela; i++) {
        if (lightKinds_[i] != tiposDaTabela[i]) {
            bate = false;
        }
    }
    if (bate) {
        for (int i = 0; i < quantasNaTabela; i++) {
            lightNames_[i] = nomesDaTabela[i];
            lightShortNames_[i] = curtosDaTabela[i];
            lightAbouts_[i] = sobreDaTabela[i];
        }
    }

    // Os valores do começo, para o reset.
    for (int i = 0; i < static_cast<int>(editableLights_.size()); ++i) {
        LightStart inicio;
        if (ambientLight(i) != nullptr) {
            inicio.intensity = ambientLight(i)->intensity();
        } else if (directionalLight(i) != nullptr) {
            inicio.intensity = directionalLight(i)->intensity();
            inicio.direction = directionalLight(i)->directionToLight();
        } else if (spotLight(i) != nullptr) {
            inicio.intensity = spotLight(i)->intensity();
            inicio.position = spotLight(i)->position();
            inicio.direction = spotLight(i)->direction();
            inicio.inner = spotLight(i)->innerCutoff();
            inicio.outer = spotLight(i)->outerCutoff();
        } else if (pointLight(i) != nullptr) {
            inicio.intensity = pointLight(i)->intensity();
            inicio.position = pointLight(i)->position();
        }
        lightStart_.push_back(inicio);
    }
}

bool Scene::lightPosition(int i, Vector3& position) const {
    if (spotLight(i) != nullptr) {
        position = spotLight(i)->position();
        return true;
    }
    if (pointLight(i) != nullptr) {
        position = pointLight(i)->position();
        return true;
    }
    return false;  // ambiente e direcional não têm posição
}

void Scene::resetLights() {
    for (int i = 0; i < lightCount(); ++i) {
        const LightStart& inicio = lightStart_[i];
        if (ambientLight(i) != nullptr) {
            ambientLight(i)->setIntensity(inicio.intensity);
        } else if (directionalLight(i) != nullptr) {
            directionalLight(i)->setIntensity(inicio.intensity);
            directionalLight(i)->setDirectionToLight(inicio.direction);
        } else if (spotLight(i) != nullptr) {
            spotLight(i)->setIntensity(inicio.intensity);
            spotLight(i)->setPosition(inicio.position);
            spotLight(i)->setDirection(inicio.direction);
            spotLight(i)->setCutoffs(inicio.inner, inicio.outer);
        } else if (pointLight(i) != nullptr) {
            pointLight(i)->setIntensity(inicio.intensity);
            pointLight(i)->setPosition(inicio.position);
        }
    }
}

AmbientLight* Scene::ambientLight(int i) {
    return dynamic_cast<AmbientLight*>(editableLights_[i]);
}
DirectionalLight* Scene::directionalLight(int i) {
    return dynamic_cast<DirectionalLight*>(editableLights_[i]);
}
PointLight* Scene::pointLight(int i) {
    return dynamic_cast<PointLight*>(editableLights_[i]);
}
SpotLight* Scene::spotLight(int i) {
    return dynamic_cast<SpotLight*>(editableLights_[i]);
}
const AmbientLight* Scene::ambientLight(int i) const {
    return dynamic_cast<const AmbientLight*>(editableLights_[i]);
}
const DirectionalLight* Scene::directionalLight(int i) const {
    return dynamic_cast<const DirectionalLight*>(editableLights_[i]);
}
const PointLight* Scene::pointLight(int i) const {
    return dynamic_cast<const PointLight*>(editableLights_[i]);
}
const SpotLight* Scene::spotLight(int i) const {
    return dynamic_cast<const SpotLight*>(editableLights_[i]);
}
