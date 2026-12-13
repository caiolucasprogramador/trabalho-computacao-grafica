#pragma once

#include "lights/Light.h"
#include "materials/Material.h"
#include "materials/Texture.h"
#include "objects/Object.h"

#include <memory>
#include <string>
#include <vector>

class CenarioArthur {
public:
    CenarioArthur();
    // objScale <= 0 ajusta o OBJ ao pátio do README (30 x 30); acima disso, é a escala fixa.
    explicit CenarioArthur(const std::string& objFilename, float objScale = 0.0f);

    const std::vector<std::unique_ptr<Object>>& objects() const { return objects_; }
    const std::vector<std::unique_ptr<Light>>& lights() const { return lights_; }
    std::vector<const Object*> objectPointers() const;
    std::vector<const Light*> lightPointers() const;

private:
    std::vector<std::unique_ptr<Texture>> textures_;
    std::vector<std::unique_ptr<Material>> materials_;
    std::vector<std::unique_ptr<Object>> objects_;
    std::vector<std::unique_ptr<Light>> lights_;
};
