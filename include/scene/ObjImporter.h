#pragma once

#include "objects/Mesh.h"

#include <memory>
#include <string>
#include <vector>

class Material;

std::vector<std::unique_ptr<Mesh>> loadObjMeshes(const std::string& filename,
                                                 const Material* material);
