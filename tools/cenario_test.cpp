// Confere os requisitos do enunciado na vila inteira (Scene = Arthur + Iuri + Caio):
//   - primeiro octante (x, y e z positivos) e dentro do pátio do README
//     (x e z de 1 a 31, nada abaixo do chão y = 1);
//   - pelo menos uma esfera, um cilindro, um cone e uma malha;
//   - pelo menos quatro materiais distintos e uma textura de imagem aplicada;
//   - as transformações usadas na cena (translação, rotação em y, rotação por
//     quatérnio, escala, cisalhamento e espelho);
//   - as luzes pontual, spot, direcional e ambiente;
//   - cada objeto tem um nome (para o pick).
// Compilar e rodar, a partir da raiz do projeto (sem Display.cpp nem main.cpp):
//   g++ -std=c++17 -O2 -pthread -Iinclude tools/cenario_test.cpp $(ls src/*/*.cpp | grep -v ui/Display.cpp | grep -v main.cpp) -o cenario_test
//   ./cenario_test
#include <algorithm>
#include <cmath>
#include <iostream>
#include <set>
#include <string>
#include <vector>

#include "lights/AmbientLight.h"
#include "lights/DirectionalLight.h"
#include "lights/PointLight.h"
#include "lights/SpotLight.h"
#include "materials/ImageTexture.h"
#include "materials/Material.h"
#include "materials/RepeatedTexture.h"
#include "objects/Cone.h"
#include "objects/Cylinder.h"
#include "objects/Mesh.h"
#include "objects/Sphere.h"
#include "scene/Scene.h"
#include "transform/TransformedObject.h"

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
    void add(const Bounds& b) {
        add(b.min);
        add(b.max);
    }
};

struct Census {
    int meshes = 0, spheres = 0, cylinders = 0, cones = 0, transformed = 0;
    std::set<const Material*> materials;
};

// Pontos de uma circunferência de raio r em torno de c, perpendicular ao eixo.
void addCircle(std::vector<Vector3>& points, const Vector3& c, const Vector3& axis, float r) {
    const Vector3 helper = std::fabs(axis.x) < 0.9f ? Vector3(1, 0, 0) : Vector3(0, 1, 0);
    const Vector3 a = axis.cross(helper).normalized();
    const Vector3 b = axis.cross(a);
    for (int i = 0; i < 360; ++i) {
        const float angle = 2.0f * 3.14159265f * static_cast<float>(i) / 360.0f;
        points.push_back(c + a * (r * std::cos(angle)) + b * (r * std::sin(angle)));
    }
}

// Pontos da superfície de um objeto (os vértices da malha; círculos com 360 pontos
// no cilindro e no cone; uma grade na esfera). Num objeto transformado, os pontos
// do modelo são levados pela matriz, então a caixa sai praticamente exata para
// qualquer transformação (translação, rotação, escala, cisalhamento e espelho).
std::vector<Vector3> surfacePoints(const Object* object, Census& census) {
    std::vector<Vector3> points;
    if (const auto* t = dynamic_cast<const TransformedObject*>(object)) {
        ++census.transformed;
        for (const Vector3& p : surfacePoints(&t->object(), census)) {
            points.push_back(t->transform().transformPoint(p));
        }
    } else if (const auto* mesh = dynamic_cast<const Mesh*>(object)) {
        ++census.meshes;
        census.materials.insert(mesh->material());
        for (const auto& vertex : mesh->vertices()) {
            points.push_back(vertex.position);
        }
    } else if (const auto* sphere = dynamic_cast<const Sphere*>(object)) {
        ++census.spheres;
        census.materials.insert(sphere->material());
        const float r = sphere->radius();
        for (int i = 0; i <= 90; ++i) {         // latitude de -90 a 90 graus, de 2 em 2
            const float lat = 3.14159265f * (static_cast<float>(i) / 90.0f - 0.5f);
            for (int j = 0; j < 180; ++j) {     // longitude de 2 em 2 graus
                const float lon = 2.0f * 3.14159265f * static_cast<float>(j) / 180.0f;
                points.push_back(sphere->center() + Vector3(r * std::cos(lat) * std::cos(lon),
                                                            r * std::sin(lat),
                                                            r * std::cos(lat) * std::sin(lon)));
            }
        }
    } else if (const auto* cylinder = dynamic_cast<const Cylinder*>(object)) {
        ++census.cylinders;
        census.materials.insert(cylinder->material());
        const Vector3 top = cylinder->baseCenter() + cylinder->axis() * cylinder->height();
        addCircle(points, cylinder->baseCenter(), cylinder->axis(), cylinder->radius());
        addCircle(points, top, cylinder->axis(), cylinder->radius());
    } else if (const auto* cone = dynamic_cast<const Cone*>(object)) {
        ++census.cones;
        census.materials.insert(cone->material());
        addCircle(points, cone->baseCenter(), cone->axis(), cone->radius());
        points.push_back(cone->apex());
    }
    return points;
}

Bounds boundsOf(const Object* object, Census& census) {
    Bounds box;
    for (const Vector3& p : surfacePoints(object, census)) {
        box.add(p);
    }
    return box;
}

bool hasNameWith(const Scene& scene, const std::string& text) {
    for (const std::string& name : scene.names()) {
        if (name.find(text) != std::string::npos) {
            return true;
        }
    }
    return false;
}

}  // namespace

int main() {
    const Scene scene;
    Census census;
    Bounds all;
    for (const Object* object : scene.originalObjects()) {
        all.add(boundsOf(object, census));
    }

    bool imageTexture = false;
    for (const Material* material : census.materials) {
        if (material != nullptr && (dynamic_cast<const ImageTexture*>(material->texture()) ||
                                    dynamic_cast<const RepeatedTexture*>(material->texture()))) {
            imageTexture = true;
        }
    }

    int ambient = 0, point = 0, spot = 0, directional = 0;
    for (const Light* light : scene.lights()) {
        ambient += dynamic_cast<const AmbientLight*>(light) != nullptr;
        point += dynamic_cast<const PointLight*>(light) != nullptr;
        spot += dynamic_cast<const SpotLight*>(light) != nullptr;
        directional += dynamic_cast<const DirectionalLight*>(light) != nullptr;
    }

    std::cout << "Objetos na cena: " << scene.objects().size() << " (malhas " << census.meshes
              << ", esferas " << census.spheres << ", cilindros " << census.cylinders
              << ", cones " << census.cones << "; transformados " << census.transformed
              << "), materiais distintos: " << census.materials.size() << '\n';
    std::cout << "Caixa envolvente: x " << all.min.x << ".." << all.max.x << ", y "
              << all.min.y << ".." << all.max.y << ", z " << all.min.z << ".." << all.max.z
              << '\n';

    check(scene.objects().size() == scene.names().size(), "cada objeto tem um nome");
    check(all.min.x > 0.0f && all.min.y > 0.0f && all.min.z > 0.0f,
          "primeiro octante: x, y e z positivos");
    check(all.min.y >= 1.0f - 1e-3f, "nada abaixo do chão (y >= 1)");
    check(all.min.x >= 1.0f - 1e-3f && all.min.z >= 1.0f - 1e-3f &&
              all.max.x <= 31.0f + 1e-3f && all.max.z <= 31.0f + 1e-3f,
          "dentro do pátio (x e z de 1 a 31)");
    check(census.meshes >= 1 && census.spheres >= 1 && census.cylinders >= 1 &&
              census.cones >= 1,
          "há malha, esfera, cilindro e cone");
    check(census.materials.size() >= 4, "pelo menos quatro materiais distintos");
    check(imageTexture, "pelo menos uma textura de imagem aplicada");

    check(census.transformed >= 6, "há objetos transformados (TransformedObject)");
    check(hasNameWith(scene, "translação"), "translação: bujões de gás");
    check(hasNameWith(scene, "rotação em y"), "rotação em torno de y: caixotes");
    check(hasNameWith(scene, "quatérnio"), "rotação em eixo arbitrário (quatérnio): balde caído");
    check(hasNameWith(scene, "escala"), "escala: barril");
    check(hasNameWith(scene, "cisalhamento"), "cisalhamento: corrimão da escada");
    check(hasNameWith(scene, "espelho"), "espelho: portão e janela da casa 72");

    check(ambient >= 1 && point >= 1 && spot >= 1 && directional >= 1,
          "luzes ambiente, pontual, spot e direcional");

    check(hasNameWith(scene, "Casa 23") && hasNameWith(scene, "Casa 14") &&
              hasNameWith(scene, "Casa 71") && hasNameWith(scene, "Casa 72"),
          "as quatro casas (23, 14, 71 e 72)");

    std::cout << (failures == 0 ? "\nTodas as conferências passaram.\n"
                                : "\nHá conferências que falharam.\n");
    return failures == 0 ? 0 : 1;
}
