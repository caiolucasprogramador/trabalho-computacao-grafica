#pragma once

#include "core/Vector3.h"
#include "materials/Material.h"
#include "materials/Texture.h"
#include "objects/Object.h"

#include <memory>
#include <string>
#include <vector>

struct ImportedObjScene {
    std::vector<std::unique_ptr<Texture>> textures;
    std::vector<std::unique_ptr<Material>> materials;
    std::vector<std::unique_ptr<Object>> objects;
    Vector3 minimum;
    Vector3 maximum;
};

ImportedObjScene loadObjScene(const std::string& filename, float scale = 1.0f);
