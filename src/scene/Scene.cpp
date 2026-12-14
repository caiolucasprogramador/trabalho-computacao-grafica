#include "scene/Scene.h"

#include <string>

Scene::Scene() {
    std::vector<std::string> arthurNames;
    const std::vector<const Object*> arthurObjects = arthur_.objectPointers();
    for (std::size_t i = 0; i < arthurObjects.size(); ++i) {
        arthurNames.push_back("Cenário do Arthur: objeto " + std::to_string(i + 1));
    }
    addObjects(arthurObjects, arthurNames);
    addObjects(caio_.objectPointers(), caio_.objectNames());

    lights_ = arthur_.lightPointers();
    const std::vector<const Light*> caioLights = caio_.lightPointers();
    lights_.insert(lights_.end(), caioLights.begin(), caioLights.end());
}

void Scene::addObjects(const std::vector<const Object*>& objects,
                       const std::vector<std::string>& names) {
    objects_.insert(objects_.end(), objects.begin(), objects.end());
    names_.insert(names_.end(), names.begin(), names.end());
}
