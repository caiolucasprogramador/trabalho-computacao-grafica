#include "scene/CenarioCaio.h"

#include "core/Vector3.h"
#include "lights/PointLight.h"
#include "materials/CheckerTexture.h"
#include "objects/Cone.h"
#include "objects/Cylinder.h"
#include "objects/Mesh.h"
#include "objects/Sphere.h"

#include <memory>
#include <utility>

namespace {

// Adiciona um quadrilátero (com coordenadas de textura repetidas uRepeat x vRepeat).
void addQuad(Mesh& mesh, const Vector3& a, const Vector3& b, const Vector3& c,
             const Vector3& d, float uRepeat, float vRepeat) {
    const int first = mesh.addVertex(a, 0.0f, 0.0f);
    const int second = mesh.addVertex(b, 0.0f, vRepeat);
    const int third = mesh.addVertex(c, uRepeat, vRepeat);
    const int fourth = mesh.addVertex(d, uRepeat, 0.0f);
    mesh.addQuad(first, second, third, fourth);
}

// Adiciona uma caixa alinhada aos eixos a uma malha (seis faces, vistas de fora em
// sentido anti-horário). Se tile > 0, a textura se repete a cada "tile" unidades do mundo;
// se tile = 0, cada face usa a textura uma vez só.
void addBox(Mesh& mesh, float xMin, float yMin, float zMin, float xMax, float yMax,
            float zMax, float tile = 0.0f) {
    const float dx = xMax - xMin;
    const float dy = yMax - yMin;
    const float dz = zMax - zMin;
    auto rep = [tile](float length) { return tile > 0.0f ? length / tile : 1.0f; };

    addQuad(mesh, {xMin, yMin, zMin}, {xMin, yMax, zMin}, {xMax, yMax, zMin},
            {xMax, yMin, zMin}, rep(dx), rep(dy));
    addQuad(mesh, {xMin, yMin, zMax}, {xMax, yMin, zMax}, {xMax, yMax, zMax},
            {xMin, yMax, zMax}, rep(dy), rep(dx));
    addQuad(mesh, {xMin, yMin, zMin}, {xMin, yMin, zMax}, {xMin, yMax, zMax},
            {xMin, yMax, zMin}, rep(dy), rep(dz));
    addQuad(mesh, {xMax, yMin, zMin}, {xMax, yMax, zMin}, {xMax, yMax, zMax},
            {xMax, yMin, zMax}, rep(dz), rep(dy));
    addQuad(mesh, {xMin, yMax, zMin}, {xMin, yMax, zMax}, {xMax, yMax, zMax},
            {xMax, yMax, zMin}, rep(dx), rep(dz));
    addQuad(mesh, {xMin, yMin, zMin}, {xMax, yMin, zMin}, {xMax, yMin, zMax},
            {xMin, yMin, zMax}, rep(dz), rep(dx));
}

// Ordem do enunciado do cenário (README): chão em y = 1.
constexpr float kGround = 1.0f;

}  // namespace

CenarioCaio::CenarioCaio() {
    auto addMaterial = [this](const Color& color, const Color& specular, float shininess,
                              const Texture* texture = nullptr) {
        // Com textura, ka e kd viram "quanto da cor da textura é refletido" (ver Material.h).
        const Color base = texture != nullptr ? Color(1.0f, 1.0f, 1.0f) : color;
        materials_.push_back(std::make_unique<Material>(base * 0.2f, base, specular,
                                                        shininess, texture));
        return materials_.back().get();
    };

    textures_.push_back(std::make_unique<CheckerTexture>(
        Color(0.62f, 0.33f, 0.25f), Color(0.52f, 0.26f, 0.20f), 2));
    const Material* brick = addMaterial({}, {0.05f, 0.05f, 0.05f}, 8.0f, textures_.back().get());
    const Material* wall = addMaterial({0.60f, 0.76f, 0.74f}, {0.08f, 0.08f, 0.08f}, 16.0f);
    const Material* roof = addMaterial({0.30f, 0.34f, 0.44f}, {0.30f, 0.30f, 0.34f}, 40.0f);
    const Material* wood = addMaterial({0.50f, 0.31f, 0.15f}, {0.10f, 0.08f, 0.06f}, 12.0f);
    const Material* glass = addMaterial({0.35f, 0.55f, 0.78f}, {0.70f, 0.70f, 0.75f}, 90.0f);
    const Material* metal = addMaterial({0.22f, 0.22f, 0.25f}, {0.65f, 0.65f, 0.70f}, 70.0f);
    const Material* leaves = addMaterial({0.14f, 0.46f, 0.16f}, {0.05f, 0.10f, 0.05f}, 10.0f);

    auto add = [this](std::unique_ptr<Object> object, const std::string& name) {
        objects_.push_back(std::move(object));
        names_.push_back(name);
    };
    auto addBoxObject = [&](const Material* material, const std::string& name, float xMin,
                            float yMin, float zMin, float xMax, float yMax, float zMax,
                            float tile = 0.0f) {
        auto mesh = std::make_unique<Mesh>(material);
        addBox(*mesh, xMin, yMin, zMin, xMax, yMax, zMax, tile);
        add(std::move(mesh), name);
    };

    // ---- Casa da direita (x de 23 a 31, z de 11 a 21), de frente para o pátio (-x).
    addBoxObject(wall, "Casa da direita: paredes", 23.4f, kGround, 11.0f, 31.0f, 7.0f, 21.0f);

    // Telhado de duas águas, com a cumeeira ao longo de z (x = 27).
    auto telhado = std::make_unique<Mesh>(roof);
    addQuad(*telhado, {23.0f, 7.0f, 11.0f}, {23.0f, 7.0f, 21.0f}, {27.0f, 10.0f, 21.0f},
            {27.0f, 10.0f, 11.0f}, 1.0f, 1.0f);
    addQuad(*telhado, {27.0f, 10.0f, 11.0f}, {27.0f, 10.0f, 21.0f}, {31.0f, 7.0f, 21.0f},
            {31.0f, 7.0f, 11.0f}, 1.0f, 1.0f);
    const int frontLeft = telhado->addVertex({23.0f, 7.0f, 11.0f}, 0.0f, 0.0f);
    const int frontRidge = telhado->addVertex({27.0f, 10.0f, 11.0f}, 0.5f, 1.0f);
    const int frontRight = telhado->addVertex({31.0f, 7.0f, 11.0f}, 1.0f, 0.0f);
    telhado->addTriangle(frontLeft, frontRidge, frontRight);
    const int backLeft = telhado->addVertex({23.0f, 7.0f, 21.0f}, 0.0f, 0.0f);
    const int backRight = telhado->addVertex({31.0f, 7.0f, 21.0f}, 1.0f, 0.0f);
    const int backRidge = telhado->addVertex({27.0f, 10.0f, 21.0f}, 0.5f, 1.0f);
    telhado->addTriangle(backLeft, backRight, backRidge);
    add(std::move(telhado), "Casa da direita: telhado");

    addBoxObject(wood, "Casa da direita: porta", 23.2f, kGround, 15.0f, 23.4f, 4.2f, 17.0f);
    addBoxObject(glass, "Casa da direita: janela 1", 23.2f, 3.0f, 12.0f, 23.4f, 5.0f, 14.0f);
    addBoxObject(glass, "Casa da direita: janela 2", 23.2f, 3.0f, 18.0f, 23.4f, 5.0f, 20.0f);

    // ---- Muro desse lado (x de 30 a 31): dois trechos ao lado da casa e a abertura do portão.
    addBoxObject(brick, "Muro da direita: trecho do fundo", 30.0f, kGround, 1.0f, 31.0f, 4.0f,
                 11.0f, 2.0f);
    addBoxObject(brick, "Muro da direita: trecho da frente", 30.0f, kGround, 21.0f, 31.0f,
                 4.0f, 23.6f, 2.0f);
    addBoxObject(brick, "Muro da direita: canto da frente", 30.0f, kGround, 28.4f, 31.0f, 4.0f,
                 30.0f, 2.0f);

    // ---- Portão: dois pilares com ponta de cone, barras verticais e duas travessas.
    const float pillarX = 30.5f;
    for (int i = 0; i < 2; ++i) {
        const float zMin = i == 0 ? 23.6f : 27.6f;
        const std::string side = i == 0 ? "esquerdo" : "direito";
        addBoxObject(brick, "Portão: pilar " + side, 29.8f, kGround, zMin, 31.0f, 5.5f,
                     zMin + 0.8f, 2.0f);
        add(std::make_unique<Cone>(Vector3(pillarX - 0.1f, 5.5f, zMin + 0.4f),
                                   Vector3(0.0f, 1.0f, 0.0f), 1.2f, 0.45f, metal),
            "Portão: ponta do pilar " + side);
    }
    for (int i = 0; i < 7; ++i) {
        add(std::make_unique<Cylinder>(Vector3(pillarX, kGround, 24.8f + 0.4f * i),
                                       Vector3(0.0f, 1.0f, 0.0f), 3.2f, 0.07f, metal),
            "Portão: barra " + std::to_string(i + 1));
    }
    addBoxObject(metal, "Portão: travessa de baixo", 30.35f, 1.6f, 24.4f, 30.65f, 1.9f, 27.6f);
    addBoxObject(metal, "Portão: travessa de cima", 30.35f, 3.4f, 24.4f, 30.65f, 3.7f, 27.6f);

    // ---- Árvore no canto de trás (entre a casa do fundo e o muro da direita).
    add(std::make_unique<Cylinder>(Vector3(26.0f, kGround, 5.0f), Vector3(0.0f, 1.0f, 0.0f),
                                   4.0f, 0.6f, wood),
        "Árvore: tronco");
    add(std::make_unique<Sphere>(Vector3(26.0f, 6.6f, 5.0f), 2.4f, leaves), "Árvore: copa");
    add(std::make_unique<Sphere>(Vector3(27.6f, 5.6f, 6.0f), 1.4f, leaves),
        "Árvore: folhagem lateral");

    // ---- Poste de luz: ilumina a frente da casa, o portão e a árvore.
    lights_.push_back(std::make_unique<PointLight>(Vector3(26.0f, 9.0f, 26.0f),
                                                   Color(0.55f, 0.50f, 0.40f)));
}

std::vector<const Light*> CenarioCaio::lightPointers() const {
    std::vector<const Light*> result;
    for (const auto& light : lights_) {
        result.push_back(light.get());
    }
    return result;
}

std::vector<const Object*> CenarioCaio::objectPointers() const {
    std::vector<const Object*> result;
    result.reserve(objects_.size());
    for (const auto& object : objects_) {
        result.push_back(object.get());
    }
    return result;
}
