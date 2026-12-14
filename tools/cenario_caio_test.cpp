// Confere as regras do README para o cenário do Caio:
//   - primeiro octante (x, y e z positivos);
//   - pátio de x e z de 1 a 31, com o chão em y = 1 (nada abaixo dele);
//   - tudo do lado da casa da direita (x de 23 a 31);
//   - tem esfera, cilindro, cone e malha, e pelo menos quatro materiais distintos.
// Compilar e rodar, a partir da raiz do projeto:
//   g++ -std=c++17 -Iinclude tools/cenario_caio_test.cpp src/scene/CenarioCaio.cpp src/objects/*.cpp src/materials/CheckerTexture.cpp src/materials/Material.cpp src/lights/PointLight.cpp -o cenario_caio_test
//   ./cenario_caio_test
#include <algorithm>
#include <cmath>
#include <iostream>
#include <set>
#include <string>

#include "objects/Cone.h"
#include "objects/Cylinder.h"
#include "objects/Mesh.h"
#include "objects/Sphere.h"
#include "scene/CenarioCaio.h"

namespace {

int failures = 0;

void check(bool condition, const std::string& what) {
    std::cout << (condition ? "  OK     " : "  FALHOU ") << what << '\n';
    if (!condition) {
        ++failures;
    }
}

struct Bounds {
    Vector3 min{1e30f, 1e30f, 1e30f};
    Vector3 max{-1e30f, -1e30f, -1e30f};
    void add(const Vector3& p) {
        min = {std::min(min.x, p.x), std::min(min.y, p.y), std::min(min.z, p.z)};
        max = {std::max(max.x, p.x), std::max(max.y, p.y), std::max(max.z, p.z)};
    }
    // Disco de raio r em torno de c, perpendicular ao eixo (unitário): limites exatos.
    void addDisk(const Vector3& c, const Vector3& axis, float r) {
        const Vector3 half(r * std::sqrt(std::max(0.0f, 1.0f - axis.x * axis.x)),
                           r * std::sqrt(std::max(0.0f, 1.0f - axis.y * axis.y)),
                           r * std::sqrt(std::max(0.0f, 1.0f - axis.z * axis.z)));
        add(c - half);
        add(c + half);
    }
    void addBall(const Vector3& c, float r) {
        add(c - Vector3(r, r, r));
        add(c + Vector3(r, r, r));
    }
};

}  // namespace

int main() {
    const CenarioCaio scene;
    Bounds all;
    std::set<const Material*> materials;
    int meshes = 0, spheres = 0, cylinders = 0, cones = 0;
    bool namesOk = scene.objects().size() == scene.objectNames().size();

    for (const auto& object : scene.objects()) {
        if (const auto* mesh = dynamic_cast<const Mesh*>(object.get())) {
            ++meshes;
            materials.insert(mesh->material());
            for (const auto& vertex : mesh->vertices()) {
                all.add(vertex.position);
            }
        } else if (const auto* sphere = dynamic_cast<const Sphere*>(object.get())) {
            ++spheres;
            materials.insert(sphere->material());
            all.addBall(sphere->center(), sphere->radius());
        } else if (const auto* cylinder = dynamic_cast<const Cylinder*>(object.get())) {
            ++cylinders;
            materials.insert(cylinder->material());
            const Vector3 top = cylinder->baseCenter() + cylinder->axis() * cylinder->height();
            all.addDisk(cylinder->baseCenter(), cylinder->axis(), cylinder->radius());
            all.addDisk(top, cylinder->axis(), cylinder->radius());
        } else if (const auto* cone = dynamic_cast<const Cone*>(object.get())) {
            ++cones;
            materials.insert(cone->material());
            all.addDisk(cone->baseCenter(), cone->axis(), cone->radius());
            all.add(cone->apex());
        }
    }

    std::cout << "Objetos: " << scene.objects().size() << " (malhas " << meshes
              << ", esferas " << spheres << ", cilindros " << cylinders << ", cones "
              << cones << "), materiais distintos: " << materials.size() << '\n';
    std::cout << "Caixa envolvente: x " << all.min.x << ".." << all.max.x << ", y "
              << all.min.y << ".." << all.max.y << ", z " << all.min.z << ".." << all.max.z
              << '\n';

    check(namesOk, "cada objeto tem um nome");
    check(all.min.x > 0.0f && all.min.y > 0.0f && all.min.z > 0.0f,
          "primeiro octante: x, y e z positivos");
    check(all.min.y >= 1.0f - 1e-4f, "nada abaixo do chão (y >= 1)");
    check(all.max.x <= 31.0f + 1e-4f && all.max.z <= 31.0f + 1e-4f &&
              all.min.z >= 1.0f - 1e-4f,
          "dentro do pátio (x e z até 31)");
    check(all.min.x >= 23.0f - 1e-4f, "tudo do lado da casa da direita (x >= 23)");
    check(meshes >= 1 && spheres >= 1 && cylinders >= 1 && cones >= 1,
          "há malha, esfera, cilindro e cone");
    check(materials.size() >= 4, "pelo menos quatro materiais distintos");

    std::cout << (failures == 0 ? "\nTodas as conferências passaram.\n"
                                : "\nHá conferências que falharam.\n");
    return failures == 0 ? 0 : 1;
}
