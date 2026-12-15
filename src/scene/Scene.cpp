#include "scene/Scene.h"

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
