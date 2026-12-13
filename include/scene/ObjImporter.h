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

// Importa e escala a cena para que o maior lado, em x ou z, ocupe `footprint`
// unidades (o pátio do README tem 30). Mantém o primeiro octante e o chão em y = 1.
ImportedObjScene loadObjSceneFitted(const std::string& filename, float footprint);
