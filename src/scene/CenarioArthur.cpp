#include "scene/CenarioArthur.h"

#include "lights/AmbientLight.h"
#include "lights/DirectionalLight.h"
#include "lights/PointLight.h"
#include "lights/SpotLight.h"
#include "materials/CheckerTexture.h"
#include "materials/Material.h"
#include "objects/Mesh.h"
#include "scene/ObjImporter.h"

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

namespace {
// Lado do pátio (x e z de 1 a 31).
constexpr float kPatioSize = 30.0f;

int addVertex(Mesh& mesh, const Vector3& point, float u, float v) {
    return mesh.addVertex(point, u, v);
}

void addQuad(Mesh& mesh, const Vector3& a, const Vector3& b,
             const Vector3& c, const Vector3& d,
             float uRepeat = 1.0f, float vRepeat = 1.0f) {
    const int first = addVertex(mesh, a, 0.0f, 0.0f);
    const int second = addVertex(mesh, b, 0.0f, vRepeat);
    const int third = addVertex(mesh, c, uRepeat, vRepeat);
    const int fourth = addVertex(mesh, d, uRepeat, 0.0f);
    mesh.addQuad(first, second, third, fourth);
}

std::unique_ptr<Mesh> makeBox(const Material* material, float xMin, float yMin,
                              float zMin, float xMax, float yMax, float zMax) {
    auto box = std::make_unique<Mesh>(material);
    addQuad(*box, {xMin, yMin, zMin}, {xMin, yMax, zMin},
            {xMax, yMax, zMin}, {xMax, yMin, zMin});
    addQuad(*box, {xMin, yMin, zMax}, {xMax, yMin, zMax},
            {xMax, yMax, zMax}, {xMin, yMax, zMax});
    addQuad(*box, {xMin, yMin, zMin}, {xMin, yMin, zMax},
            {xMin, yMax, zMax}, {xMin, yMax, zMin});
    addQuad(*box, {xMax, yMin, zMin}, {xMax, yMax, zMin},
            {xMax, yMax, zMax}, {xMax, yMin, zMax});
    addQuad(*box, {xMin, yMax, zMin}, {xMin, yMax, zMax},
            {xMax, yMax, zMax}, {xMax, yMax, zMin});
    addQuad(*box, {xMin, yMin, zMin}, {xMax, yMin, zMin},
            {xMax, yMin, zMax}, {xMin, yMin, zMax});
    return box;
}

std::unique_ptr<Material> makeMaterial(const Color& color, const Color& specular,
                                       float shininess, const Texture* texture = nullptr) {
    return std::make_unique<Material>(color * 0.2f, color, specular,
                                      shininess, texture);
}

void addDefaultLights(std::vector<std::unique_ptr<Light>>& lights) {
    lights.push_back(std::make_unique<AmbientLight>(Color(0.18f, 0.18f, 0.18f)));
    lights.push_back(std::make_unique<PointLight>(
        Vector3(16.0f, 8.0f, 17.0f), Color(0.75f, 0.70f, 0.62f)));
    lights.push_back(std::make_unique<SpotLight>(
        Vector3(16.0f, 8.0f, 17.0f), Vector3(0.0f, -0.5f, -1.0f),
        0.30f, 0.55f, Color(0.65f, 0.72f, 1.0f)));
    lights.push_back(std::make_unique<DirectionalLight>(
        Vector3(1.0f, 2.0f, 1.0f), Color(0.25f, 0.28f, 0.32f)));
}

void addLightsForBounds(std::vector<std::unique_ptr<Light>>& lights,
                        const Vector3& minimum, const Vector3& maximum) {
    const Vector3 size = maximum - minimum;
    const Vector3 center = (minimum + maximum) * 0.5f;
    const float height = std::max(size.y, 1.0f);
    const Vector3 lightPosition(center.x, maximum.y + height, center.z);

    lights.push_back(std::make_unique<AmbientLight>(Color(0.18f, 0.18f, 0.18f)));
    lights.push_back(std::make_unique<PointLight>(
        lightPosition, Color(0.75f, 0.70f, 0.62f)));
    lights.push_back(std::make_unique<SpotLight>(
        lightPosition, Vector3(0.0f, -1.0f, 0.0f),
        0.30f, 0.55f, Color(0.65f, 0.72f, 1.0f)));
    lights.push_back(std::make_unique<DirectionalLight>(
        Vector3(1.0f, 2.0f, 1.0f), Color(0.25f, 0.28f, 0.32f)));
}
}

CenarioArthur::CenarioArthur() {
    textures_.push_back(std::make_unique<CheckerTexture>(
        Color(0.38f, 0.56f, 0.26f), Color(0.23f, 0.38f, 0.16f), 8));
    materials_.push_back(makeMaterial(
        {1.0f, 1.0f, 1.0f}, {0.05f, 0.05f, 0.05f}, 8.0f, textures_.back().get()));
    materials_.push_back(makeMaterial({0.78f, 0.62f, 0.38f},
                                      {0.08f, 0.08f, 0.08f}, 16.0f));
    materials_.push_back(makeMaterial({0.55f, 0.16f, 0.10f},
                                      {0.32f, 0.28f, 0.24f}, 48.0f));
    materials_.push_back(makeMaterial({0.55f, 0.52f, 0.46f},
                                      {0.18f, 0.18f, 0.18f}, 12.0f));

    const Material* floorMaterial = materials_[0].get();
    const Material* wallMaterial = materials_[1].get();
    const Material* roofMaterial = materials_[2].get();
    const Material* stoneMaterial = materials_[3].get();

    auto floor = std::make_unique<Mesh>(floorMaterial);
    addQuad(*floor, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 31.0f},
            {31.0f, 1.0f, 31.0f}, {31.0f, 1.0f, 1.0f}, 4.0f, 4.0f);
    objects_.push_back(std::move(floor));

    objects_.push_back(makeBox(wallMaterial, 10.0f, 1.0f, 1.0f,
                               22.0f, 7.0f, 9.0f));

    auto roof = std::make_unique<Mesh>(roofMaterial);
    addQuad(*roof, {10.0f, 7.0f, 1.0f}, {10.0f, 7.0f, 9.0f},
            {16.0f, 10.0f, 9.0f}, {16.0f, 10.0f, 1.0f});
    addQuad(*roof, {16.0f, 10.0f, 1.0f}, {16.0f, 10.0f, 9.0f},
            {22.0f, 7.0f, 9.0f}, {22.0f, 7.0f, 1.0f});
    const int frontLeft = addVertex(*roof, {10.0f, 7.0f, 1.0f}, 0.0f, 0.0f);
    const int frontRidge = addVertex(*roof, {16.0f, 10.0f, 1.0f}, 0.5f, 1.0f);
    const int frontRight = addVertex(*roof, {22.0f, 7.0f, 1.0f}, 1.0f, 0.0f);
    roof->addTriangle(frontLeft, frontRidge, frontRight);
    const int backLeft = addVertex(*roof, {10.0f, 7.0f, 9.0f}, 0.0f, 0.0f);
    const int backRight = addVertex(*roof, {22.0f, 7.0f, 9.0f}, 1.0f, 0.0f);
    const int backRidge = addVertex(*roof, {16.0f, 10.0f, 9.0f}, 0.5f, 1.0f);
    roof->addTriangle(backLeft, backRight, backRidge);
    objects_.push_back(std::move(roof));

    for (int step = 0; step < 4; ++step) {
        const float zMin = 9.0f + static_cast<float>(step);
        const float top = 2.5f - 0.35f * static_cast<float>(step);
        objects_.push_back(makeBox(stoneMaterial, 14.5f, 1.0f, zMin,
                                   17.5f, top, zMin + 1.0f));
    }

    objects_.push_back(makeBox(stoneMaterial, 1.0f, 1.0f, 30.0f,
                               31.0f, 4.0f, 31.0f));

    addDefaultLights(lights_);
}

CenarioArthur::CenarioArthur(const std::string& objFilename, float objScale) {
    ImportedObjScene imported = objScale > 0.0f
                                    ? loadObjScene(objFilename, objScale)
                                    : loadObjSceneFitted(objFilename, kPatioSize);
    textures_ = std::move(imported.textures);
    materials_ = std::move(imported.materials);
    for (auto& object : imported.objects) {
        objects_.push_back(std::move(object));
    }
    addLightsForBounds(lights_, imported.minimum, imported.maximum);
}

std::vector<const Object*> CenarioArthur::objectPointers() const {
    std::vector<const Object*> result;
    result.reserve(objects_.size());
    for (const auto& object : objects_) {
        result.push_back(object.get());
    }
    return result;
}

std::vector<const Light*> CenarioArthur::lightPointers() const {
    std::vector<const Light*> result;
    result.reserve(lights_.size());
    for (const auto& light : lights_) {
        result.push_back(light.get());
    }
    return result;
}
