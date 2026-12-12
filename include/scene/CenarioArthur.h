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
    explicit CenarioArthur(const std::string& objFilename, float objScale = 1.0f);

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
