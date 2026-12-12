#include "scene/ObjExporter.h"

#include "materials/ImageTexture.h"
#include "materials/Material.h"
#include "objects/Mesh.h"
#include "scene/CenarioArthur.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
struct MeshEntry {
    const Mesh* mesh;
    std::string name;
};

std::string materialName(std::size_t index) {
    return "material_" + std::to_string(index + 1);
}

void writeMaterialLibrary(const std::filesystem::path& filename,
                          const std::vector<const Material*>& materials) {
    std::ofstream output(filename);
    if (!output) {
        throw std::runtime_error("Nao foi possivel criar o arquivo de materiais: " +
                                 filename.string());
    }

    output << std::setprecision(9);
    for (std::size_t i = 0; i < materials.size(); ++i) {
        const Material& material = *materials[i];
        output << "newmtl " << materialName(i) << '\n'
               << "Ka " << material.ambient().r << ' ' << material.ambient().g << ' '
               << material.ambient().b << '\n'
               << "Kd " << material.diffuse().r << ' ' << material.diffuse().g << ' '
               << material.diffuse().b << '\n'
               << "Ks " << material.specular().r << ' ' << material.specular().g << ' '
               << material.specular().b << '\n'
               << "Ns " << material.shininess() << '\n';

        if (const auto* image = dynamic_cast<const ImageTexture*>(material.texture())) {
            output << "map_Kd " << image->filename() << '\n';
        } else if (material.texture() != nullptr) {
            std::cerr << "Aviso: textura procedural nao pode ser exportada como map_Kd "
                      << "para " << materialName(i) << ".\n";
        }
        output << '\n';
    }

    if (!output) {
        throw std::runtime_error("Erro ao gravar o arquivo de materiais: " +
                                 filename.string());
    }
}
}

void exportObj(const std::vector<const Object*>& objects,
               const std::string& filename) {
    const std::filesystem::path objPath(filename);
    const std::filesystem::path mtlPath =
        objPath.parent_path() / (objPath.stem().string() + ".mtl");

    std::vector<MeshEntry> meshes;
    std::vector<const Material*> materials;
    for (std::size_t i = 0; i < objects.size(); ++i) {
        const auto* mesh = dynamic_cast<const Mesh*>(objects[i]);
        if (mesh == nullptr) {
            std::cerr << "Aviso: objeto " << i + 1
                      << " nao e Mesh; ignorado na exportacao OBJ.\n";
            continue;
        }

        meshes.push_back({mesh, "object_" + std::to_string(i + 1)});
        const Material* material = mesh->material();
        if (material != nullptr &&
            std::find(materials.begin(), materials.end(), material) == materials.end()) {
            materials.push_back(material);
        }
    }

    if (!materials.empty()) {
        writeMaterialLibrary(mtlPath, materials);
    }

    std::ofstream output(objPath);
    if (!output) {
        throw std::runtime_error("Nao foi possivel criar o arquivo OBJ: " + filename);
    }

    output << "# Exportado do cenario da Vila do Chaves\n";
    if (!materials.empty()) {
        output << "mtllib " << mtlPath.filename().string() << '\n';
    }
    output << std::setprecision(9);

    std::size_t vertexOffset = 0;
    for (const MeshEntry& entry : meshes) {
        const Mesh& mesh = *entry.mesh;
        output << "\no " << entry.name << '\n';

        for (const Mesh::Vertex& vertex : mesh.vertices()) {
            output << "v " << vertex.position.x << ' ' << vertex.position.z << ' '
                   << vertex.position.y << '\n';
        }
        for (const Mesh::Vertex& vertex : mesh.vertices()) {
            output << "vt " << vertex.u << ' ' << vertex.v << '\n';
        }

        if (mesh.material() != nullptr) {
            const auto material = std::find(materials.begin(), materials.end(),
                                            mesh.material());
            output << "usemtl "
                   << materialName(static_cast<std::size_t>(material - materials.begin()))
                   << '\n';
        }

        for (const Mesh::Triangle& triangle : mesh.triangles()) {
            const std::size_t first =
                vertexOffset + static_cast<std::size_t>(triangle.i1) + 1;
            const std::size_t second =
                vertexOffset + static_cast<std::size_t>(triangle.i2) + 1;
            const std::size_t third =
                vertexOffset + static_cast<std::size_t>(triangle.i3) + 1;
            output << "f " << first << '/' << first << ' '
                   << third << '/' << third << ' '
                   << second << '/' << second << '\n';
        }

        vertexOffset += mesh.vertices().size();
    }

    if (!output) {
        throw std::runtime_error("Erro ao gravar o arquivo OBJ: " + filename);
    }
}

void exportObj(const CenarioArthur& scene, const std::string& filename) {
    exportObj(scene.objectPointers(), filename);
}
