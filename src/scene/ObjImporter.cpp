#include "scene/ObjImporter.h"

#include "materials/ImageTexture.h"
#include "objects/Cone.h"
#include "objects/Cylinder.h"
#include "objects/Mesh.h"
#include "objects/Sphere.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace {
constexpr std::size_t noTextureCoordinate = std::numeric_limits<std::size_t>::max();

struct TextureCoordinate {
    float u = 0.0f;
    float v = 0.0f;
};

struct FaceCorner {
    std::size_t position;
    std::size_t textureCoordinate;
};

struct Face {
    std::vector<FaceCorner> corners;
    std::size_t line;
};

struct ObjGroup {
    std::string objectName;
    std::string materialName;
    std::vector<Face> faces;
};

struct Point2 {
    double x;
    double y;
};

struct MaterialDefinition {
    Color ambient{0.16f, 0.16f, 0.16f};
    Color diffuse{0.8f, 0.8f, 0.8f};
    Color specular{0.1f, 0.1f, 0.1f};
    float shininess = 24.0f;
    std::filesystem::path diffuseTexture;
};

[[noreturn]] void parseError(const std::string& filename, std::size_t line,
                             const std::string& message) {
    throw std::runtime_error(filename + ":" + std::to_string(line) + ": " + message);
}

std::string trim(std::string value) {
    const auto notSpace = [](unsigned char ch) { return !std::isspace(ch); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), notSpace));
    value.erase(std::find_if(value.rbegin(), value.rend(), notSpace).base(), value.end());
    return value;
}

std::size_t resolveIndex(const std::string& value, std::size_t count,
                         const std::string& filename, std::size_t line) {
    long long index = 0;
    try {
        std::size_t parsedLength = 0;
        index = std::stoll(value, &parsedLength);
        if (parsedLength != value.size()) {
            parseError(filename, line, "indice OBJ invalido: " + value);
        }
    } catch (const std::exception&) {
        parseError(filename, line, "indice OBJ invalido: " + value);
    }

    if (index == 0) {
        parseError(filename, line, "indices OBJ comecam em 1; indice 0 invalido");
    }

    const long long resolved = index > 0
        ? index - 1
        : static_cast<long long>(count) + index;
    if (resolved < 0 || static_cast<unsigned long long>(resolved) >= count) {
        parseError(filename, line, "indice OBJ fora do intervalo: " + value);
    }
    return static_cast<std::size_t>(resolved);
}

FaceCorner parseFaceCorner(const std::string& token, std::size_t positionCount,
                           std::size_t textureCoordinateCount,
                           const std::string& filename, std::size_t line) {
    const std::size_t firstSlash = token.find('/');
    const std::string positionToken = token.substr(0, firstSlash);
    if (positionToken.empty()) {
        parseError(filename, line, "vertice sem indice de posicao na face");
    }

    FaceCorner corner{resolveIndex(positionToken, positionCount, filename, line),
                      noTextureCoordinate};
    if (firstSlash != std::string::npos) {
        const std::size_t secondSlash = token.find('/', firstSlash + 1);
        const std::size_t textureEnd = secondSlash == std::string::npos
            ? token.size()
            : secondSlash;
        const std::string textureToken =
            token.substr(firstSlash + 1, textureEnd - firstSlash - 1);
        if (!textureToken.empty()) {
            corner.textureCoordinate =
                resolveIndex(textureToken, textureCoordinateCount, filename, line);
        }
    }
    return corner;
}

Point2 project(const Vector3& point, int droppedAxis) {
    if (droppedAxis == 0) {
        return {point.y, point.z};
    }
    if (droppedAxis == 1) {
        return {point.x, point.z};
    }
    return {point.x, point.y};
}

double cross2(const Point2& a, const Point2& b, const Point2& c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

double distanceSquared(const Point2& a, const Point2& b) {
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    return dx * dx + dy * dy;
}

bool pointInTriangle(const Point2& point, const Point2& a, const Point2& b,
                     const Point2& c, double orientation, double epsilon) {
    return cross2(a, b, point) * orientation >= -epsilon &&
           cross2(b, c, point) * orientation >= -epsilon &&
           cross2(c, a, point) * orientation >= -epsilon;
}

std::vector<std::array<std::size_t, 3>> triangulate(
    const Face& face, const std::vector<Vector3>& positions, float scale,
    const std::string& filename) {
    std::vector<std::size_t> corners;
    corners.reserve(face.corners.size());
    for (std::size_t i = 0; i < face.corners.size(); ++i) {
        if (corners.empty() ||
            positions[face.corners[corners.back()].position].x !=
                positions[face.corners[i].position].x ||
            positions[face.corners[corners.back()].position].y !=
                positions[face.corners[i].position].y ||
            positions[face.corners[corners.back()].position].z !=
                positions[face.corners[i].position].z) {
            corners.push_back(i);
        }
    }
    if (corners.size() > 1) {
        const Vector3& first = positions[face.corners[corners.front()].position];
        const Vector3& last = positions[face.corners[corners.back()].position];
        if (first.x == last.x && first.y == last.y && first.z == last.z) {
            corners.pop_back();
        }
    }
    if (corners.size() < 3) {
        return {};
    }

    std::vector<Vector3> points3d;
    points3d.reserve(corners.size());
    for (std::size_t corner : corners) {
        const Vector3& source = positions[face.corners[corner].position];
        points3d.emplace_back(source.x * scale, source.y * scale, source.z * scale);
    }

    Vector3 normal(0.0f, 0.0f, 0.0f);
    for (std::size_t i = 0; i < points3d.size(); ++i) {
        const Vector3& current = points3d[i];
        const Vector3& next = points3d[(i + 1) % points3d.size()];
        normal.x += (current.y - next.y) * (current.z + next.z);
        normal.y += (current.z - next.z) * (current.x + next.x);
        normal.z += (current.x - next.x) * (current.y + next.y);
    }

    const double absX = std::fabs(normal.x);
    const double absY = std::fabs(normal.y);
    const double absZ = std::fabs(normal.z);
    if (std::max({absX, absY, absZ}) <= 1e-12) {
        return {};
    }
    const int droppedAxis = absX >= absY && absX >= absZ ? 0
                          : absY >= absZ ? 1 : 2;

    std::vector<Point2> points2d;
    points2d.reserve(points3d.size());
    for (const Vector3& point : points3d) {
        points2d.push_back(project(point, droppedAxis));
    }

    double minX = points2d.front().x;
    double maxX = minX;
    double minY = points2d.front().y;
    double maxY = minY;
    for (const Point2& point : points2d) {
        minX = std::min(minX, point.x);
        maxX = std::max(maxX, point.x);
        minY = std::min(minY, point.y);
        maxY = std::max(maxY, point.y);
    }
    const double extent = std::max(maxX - minX, maxY - minY);
    if (extent <= 1e-12) {
        return {};
    }
    const double linearEpsilon = std::max(1e-9, extent * 1e-8);
    const double areaEpsilon = std::max(1e-18, extent * extent * 1e-9);

    bool removedVertex = true;
    while (removedVertex && points2d.size() > 3) {
        removedVertex = false;
        for (std::size_t i = 0; i < points2d.size(); ++i) {
            const std::size_t previous = (i + points2d.size() - 1) % points2d.size();
            const std::size_t next = (i + 1) % points2d.size();
            if (distanceSquared(points2d[i], points2d[previous]) <=
                linearEpsilon * linearEpsilon) {
                points2d.erase(points2d.begin() + static_cast<std::ptrdiff_t>(i));
                corners.erase(corners.begin() + static_cast<std::ptrdiff_t>(i));
                removedVertex = true;
                break;
            }

            const double turn = cross2(points2d[previous], points2d[i], points2d[next]);
            const double ax = points2d[i].x - points2d[previous].x;
            const double ay = points2d[i].y - points2d[previous].y;
            const double bx = points2d[next].x - points2d[i].x;
            const double by = points2d[next].y - points2d[i].y;
            const bool between = ax * bx + ay * by >= -areaEpsilon;
            if (std::fabs(turn) <= areaEpsilon && between) {
                points2d.erase(points2d.begin() + static_cast<std::ptrdiff_t>(i));
                corners.erase(corners.begin() + static_cast<std::ptrdiff_t>(i));
                removedVertex = true;
                break;
            }
        }
    }
    if (points2d.size() < 3) {
        return {};
    }

    double area = 0.0;
    for (std::size_t i = 0; i < points2d.size(); ++i) {
        const Point2& current = points2d[i];
        const Point2& next = points2d[(i + 1) % points2d.size()];
        area += current.x * next.y - next.x * current.y;
    }
    if (std::fabs(area) <= areaEpsilon) {
        return {};
    }
    const double orientation = area > 0.0 ? 1.0 : -1.0;

    std::vector<std::size_t> remaining(points2d.size());
    for (std::size_t i = 0; i < remaining.size(); ++i) {
        remaining[i] = i;
    }

    std::vector<std::array<std::size_t, 3>> triangles;
    triangles.reserve(remaining.size() - 2);
    while (remaining.size() > 3) {
        bool clippedEar = false;
        for (std::size_t i = 0; i < remaining.size(); ++i) {
            const std::size_t previous =
                remaining[(i + remaining.size() - 1) % remaining.size()];
            const std::size_t current = remaining[i];
            const std::size_t next = remaining[(i + 1) % remaining.size()];
            if (cross2(points2d[previous], points2d[current], points2d[next]) *
                    orientation <= areaEpsilon) {
                continue;
            }

            bool containsAnotherCorner = false;
            for (std::size_t candidate : remaining) {
                if (candidate == previous || candidate == current || candidate == next) {
                    continue;
                }
                if (pointInTriangle(points2d[candidate], points2d[previous],
                                    points2d[current], points2d[next],
                                    orientation, areaEpsilon)) {
                    containsAnotherCorner = true;
                    break;
                }
            }
            if (containsAnotherCorner) {
                continue;
            }

            triangles.push_back({corners[previous], corners[current], corners[next]});
            remaining.erase(remaining.begin() + static_cast<std::ptrdiff_t>(i));
            clippedEar = true;
            break;
        }

        if (!clippedEar) {
            parseError(filename, face.line,
                       "nao foi possivel triangular o poligono da face");
        }
    }

    if (std::fabs(cross2(points2d[remaining[0]], points2d[remaining[1]],
                         points2d[remaining[2]])) > areaEpsilon) {
        triangles.push_back(
            {corners[remaining[0]], corners[remaining[1]], corners[remaining[2]]});
    }
    return triangles;
}

void parseMtl(const std::filesystem::path& filename,
              std::map<std::string, MaterialDefinition>& definitions) {
    std::ifstream input(filename);
    if (!input) {
        std::cerr << "Aviso: nao foi possivel abrir o MTL: " << filename.string()
                  << "; as faces usarao o material padrao.\n";
        return;
    }

    MaterialDefinition* current = nullptr;
    std::string lineText;
    std::size_t lineNumber = 0;
    while (std::getline(input, lineText)) {
        ++lineNumber;
        const std::size_t comment = lineText.find('#');
        if (comment != std::string::npos) {
            lineText.erase(comment);
        }
        std::istringstream line(lineText);
        std::string record;
        if (!(line >> record)) {
            continue;
        }

        if (record == "newmtl") {
            std::string name;
            std::getline(line >> std::ws, name);
            name = trim(name);
            if (name.empty()) {
                parseError(filename.string(), lineNumber, "newmtl sem nome");
            }
            current = &definitions[name];
        } else if (current != nullptr &&
                   (record == "Ka" || record == "Kd" || record == "Ks")) {
            Color color;
            if (!(line >> color.r >> color.g >> color.b) ||
                !std::isfinite(color.r) || !std::isfinite(color.g) ||
                !std::isfinite(color.b) || color.r < 0.0f ||
                color.g < 0.0f || color.b < 0.0f) {
                parseError(filename.string(), lineNumber, "cor MTL invalida");
            }
            if (record == "Ka") {
                current->ambient = color;
            } else if (record == "Kd") {
                current->diffuse = color;
            } else {
                current->specular = color;
            }
        } else if (current != nullptr && record == "Ns") {
            if (!(line >> current->shininess) ||
                !std::isfinite(current->shininess) || current->shininess <= 0.0f) {
                parseError(filename.string(), lineNumber, "Ns MTL deve ser positivo");
            }
        } else if (current != nullptr && record == "map_Kd") {
            std::string value;
            std::getline(line >> std::ws, value);
            value = trim(value);
            if (!value.empty() && value.front() == '"') {
                const std::size_t closeQuote = value.find('"', 1);
                if (closeQuote != std::string::npos) {
                    value = value.substr(1, closeQuote - 1);
                }
            } else if (!value.empty() && value.front() == '-') {
                const std::size_t lastSpace = value.find_last_of(" \t");
                if (lastSpace != std::string::npos) {
                    value = value.substr(lastSpace + 1);
                }
            }
            if (!value.empty()) {
                current->diffuseTexture = filename.parent_path() / value;
            }
        }
    }
    if (input.bad()) {
        throw std::runtime_error("Erro ao ler o MTL: " + filename.string());
    }
}

void loadMaterialLibraries(const std::filesystem::path& objPath,
                           const std::vector<std::string>& libraryNames,
                           ImportedObjScene& result,
                           std::map<std::string, const Material*>& materialsByName) {
    std::map<std::string, MaterialDefinition> definitions;
    for (const std::string& libraryName : libraryNames) {
        parseMtl(objPath.parent_path() / libraryName, definitions);
    }

    for (const auto& entry : definitions) {
        const MaterialDefinition& definition = entry.second;
        const Texture* texture = nullptr;
        if (!definition.diffuseTexture.empty()) {
            std::string extension = definition.diffuseTexture.extension().string();
            std::transform(extension.begin(), extension.end(), extension.begin(),
                           [](unsigned char ch) {
                               return static_cast<char>(std::tolower(ch));
                           });
            if (extension != ".ppm") {
                std::cerr << "Aviso: map_Kd aceita apenas PPM no momento; ignorando "
                          << definition.diffuseTexture.string() << ".\n";
            } else {
                try {
                    auto image = std::make_unique<ImageTexture>(
                        definition.diffuseTexture.string());
                    texture = image.get();
                    result.textures.push_back(std::move(image));
                } catch (const std::exception& error) {
                    std::cerr << "Aviso: textura MTL nao carregada: "
                              << error.what() << '\n';
                }
            }
        }

        auto material = std::make_unique<Material>(
            definition.ambient, definition.diffuse, definition.specular,
            definition.shininess, texture);
        materialsByName[entry.first] = material.get();
        result.materials.push_back(std::move(material));
    }

    auto fallback = std::make_unique<Material>(
        Color(0.16f, 0.16f, 0.16f), Color(0.72f, 0.72f, 0.72f),
        Color(0.15f, 0.15f, 0.15f), 24.0f, nullptr);
    materialsByName[""] = fallback.get();
    materialsByName["__default"] = fallback.get();
    result.materials.push_back(std::move(fallback));
}

enum class PrimitiveKind {
    None,
    Sphere,
    Cylinder,
    Cone
};

PrimitiveKind primitiveKind(const std::string& objectName) {
    std::string name = objectName;
    const std::size_t suffix = name.rfind('.');
    if (suffix != std::string::npos && suffix + 1 < name.size() &&
        std::all_of(name.begin() + static_cast<std::ptrdiff_t>(suffix + 1),
                    name.end(), [](unsigned char ch) { return std::isdigit(ch); })) {
        name.erase(suffix);
    }
    std::transform(name.begin(), name.end(), name.begin(),
                   [](unsigned char ch) {
                       return static_cast<char>(std::tolower(ch));
                   });
    if (name == "sphere") {
        return PrimitiveKind::Sphere;
    }
    if (name == "cylinder") {
        return PrimitiveKind::Cylinder;
    }
    if (name == "cone") {
        return PrimitiveKind::Cone;
    }
    return PrimitiveKind::None;
}

std::unique_ptr<Object> makeAnalyticPrimitive(const std::string& objectName,
                                              const Mesh& mesh) {
    const PrimitiveKind kind = primitiveKind(objectName);
    if (kind == PrimitiveKind::None) {
        return nullptr;
    }

    std::set<std::tuple<float, float, float>> uniquePositionSet;
    std::vector<Vector3> positions;
    for (const Mesh::Vertex& vertex : mesh.vertices()) {
        const Vector3& point = vertex.position;
        if (uniquePositionSet.emplace(point.x, point.y, point.z).second) {
            positions.push_back(point);
        }
    }
    if (positions.size() < 4) {
        std::cerr << "Aviso: '" << objectName
                  << "' nao tem vertices suficientes para reconhecer a primitiva; "
                  << "mantendo como malha.\n";
        return nullptr;
    }

    Vector3 minimum(std::numeric_limits<float>::max(),
                    std::numeric_limits<float>::max(),
                    std::numeric_limits<float>::max());
    Vector3 maximum(std::numeric_limits<float>::lowest(),
                    std::numeric_limits<float>::lowest(),
                    std::numeric_limits<float>::lowest());
    for (const Vector3& point : positions) {
        minimum.x = std::min(minimum.x, point.x);
        minimum.y = std::min(minimum.y, point.y);
        minimum.z = std::min(minimum.z, point.z);
        maximum.x = std::max(maximum.x, point.x);
        maximum.y = std::max(maximum.y, point.y);
        maximum.z = std::max(maximum.z, point.z);
    }

    const Vector3 size = maximum - minimum;
    const Vector3 center = (minimum + maximum) * 0.5f;
    const float tolerance = std::max(1e-4f,
        std::max({size.x, size.y, size.z}) * 0.02f);

    if (kind == PrimitiveKind::Sphere) {
        const float radius = (size.x + size.y + size.z) / 6.0f;
        if (radius <= 0.0f || std::fabs(size.x - size.y) > tolerance ||
            std::fabs(size.x - size.z) > tolerance) {
            std::cerr << "Aviso: '" << objectName
                      << "' nao e uma esfera uniforme; mantendo como malha.\n";
            return nullptr;
        }
        for (const Vector3& point : positions) {
            if (std::fabs((point - center).length() - radius) > tolerance) {
                std::cerr << "Aviso: a geometria de '" << objectName
                          << "' nao corresponde a uma esfera; mantendo como malha.\n";
                return nullptr;
            }
        }
        return std::make_unique<Sphere>(center, radius, mesh.material());
    }

    const float radiusX = size.x * 0.5f;
    const float radiusZ = size.z * 0.5f;
    if (radiusX <= 0.0f || radiusZ <= 0.0f ||
        std::fabs(radiusX - radiusZ) > tolerance || size.y <= tolerance) {
        std::cerr << "Aviso: '" << objectName
                  << "' nao esta alinhado ao eixo vertical ou nao e circular; "
                  << "mantendo como malha.\n";
        return nullptr;
    }

    const float radius = (radiusX + radiusZ) * 0.5f;
    const auto radialDistance = [center](const Vector3& point) {
        const float dx = point.x - center.x;
        const float dz = point.z - center.z;
        return std::sqrt(dx * dx + dz * dz);
    };

    if (kind == PrimitiveKind::Cylinder) {
        for (const Vector3& point : positions) {
            if (std::fabs(radialDistance(point) - radius) > tolerance) {
                std::cerr << "Aviso: a geometria de '" << objectName
                          << "' nao corresponde a um cilindro reto; "
                          << "mantendo como malha.\n";
                return nullptr;
            }
        }
        return std::make_unique<Cylinder>(
            Vector3(center.x, minimum.y, center.z), Vector3(0.0f, 1.0f, 0.0f),
            size.y, radius, mesh.material());
    }

    float radiusAtMinimum = 0.0f;
    float radiusAtMaximum = 0.0f;
    const float endTolerance = std::max(1e-5f, size.y * 1e-5f);
    for (const Vector3& point : positions) {
        const float pointRadius = radialDistance(point);
        if (std::fabs(point.y - minimum.y) <= endTolerance) {
            radiusAtMinimum = std::max(radiusAtMinimum, pointRadius);
        }
        if (std::fabs(point.y - maximum.y) <= endTolerance) {
            radiusAtMaximum = std::max(radiusAtMaximum, pointRadius);
        }
    }

    const bool baseAtMinimum = radiusAtMinimum > radiusAtMaximum;
    const float baseRadius = baseAtMinimum ? radiusAtMinimum : radiusAtMaximum;
    const float apexRadius = baseAtMinimum ? radiusAtMaximum : radiusAtMinimum;
    if (baseRadius <= 0.0f || apexRadius > tolerance) {
        std::cerr << "Aviso: a geometria de '" << objectName
                  << "' nao corresponde a um cone reto; mantendo como malha.\n";
        return nullptr;
    }

    const float baseY = baseAtMinimum ? minimum.y : maximum.y;
    const float apexY = baseAtMinimum ? maximum.y : minimum.y;
    for (const Vector3& point : positions) {
        const float expectedRadius = baseRadius *
            (1.0f - std::fabs(point.y - baseY) / size.y);
        if (std::fabs(radialDistance(point) - expectedRadius) > tolerance) {
            std::cerr << "Aviso: a geometria de '" << objectName
                      << "' nao corresponde a um cone reto; mantendo como malha.\n";
            return nullptr;
        }
    }

    const Vector3 axis(0.0f, apexY > baseY ? 1.0f : -1.0f, 0.0f);
    return std::make_unique<Cone>(
        Vector3(center.x, baseY, center.z), axis, size.y, baseRadius,
        mesh.material());
}
}

ImportedObjScene loadObjScene(const std::string& filename, float scale) {
    if (!std::isfinite(scale) || scale <= 0.0f) {
        throw std::invalid_argument("A escala do OBJ deve ser positiva e finita");
    }

    const std::filesystem::path objPath(filename);
    std::ifstream input(objPath);
    if (!input) {
        throw std::runtime_error("Nao foi possivel abrir o arquivo OBJ: " + filename);
    }

    std::vector<Vector3> positions;
    std::vector<TextureCoordinate> textureCoordinates;
    std::vector<ObjGroup> groups(1);
    std::vector<std::string> materialLibraries;
    std::string lineText;
    std::size_t lineNumber = 0;

    while (std::getline(input, lineText)) {
        ++lineNumber;
        std::istringstream line(lineText);
        std::string record;
        if (!(line >> record) || record[0] == '#') {
            continue;
        }

        if (record == "v") {
            Vector3 position;
            if (!(line >> position.x >> position.y >> position.z) ||
                !std::isfinite(position.x) || !std::isfinite(position.y) ||
                !std::isfinite(position.z)) {
                parseError(filename, lineNumber, "vertice OBJ invalido");
            }
            positions.push_back(position);
        } else if (record == "vt") {
            TextureCoordinate coordinate;
            if (!(line >> coordinate.u)) {
                parseError(filename, lineNumber, "coordenada de textura OBJ invalida");
            }
            if (!(line >> coordinate.v)) {
                line.clear();
                coordinate.v = 0.0f;
            }
            if (!std::isfinite(coordinate.u) || !std::isfinite(coordinate.v)) {
                parseError(filename, lineNumber, "coordenada de textura OBJ invalida");
            }
            textureCoordinates.push_back(coordinate);
        } else if (record == "f") {
            Face face;
            face.line = lineNumber;
            std::string token;
            while (line >> token) {
                if (!token.empty() && token[0] == '#') {
                    break;
                }
                face.corners.push_back(parseFaceCorner(
                    token, positions.size(), textureCoordinates.size(),
                    filename, lineNumber));
            }
            if (face.corners.size() > 1 &&
                face.corners.front().position == face.corners.back().position) {
                face.corners.pop_back();
            }
            if (face.corners.size() < 3) {
                parseError(filename, lineNumber, "face OBJ tem menos de 3 vertices");
            }
            groups.back().faces.push_back(std::move(face));
        } else if (record == "usemtl") {
            std::string name;
            std::getline(line >> std::ws, name);
            name = trim(name);
            if (!groups.back().faces.empty() && groups.back().materialName != name) {
                const std::string objectName = groups.back().objectName;
                groups.emplace_back();
                groups.back().objectName = objectName;
            }
            groups.back().materialName = name;
        } else if (record == "o" || record == "g") {
            if (!groups.back().faces.empty()) {
                const std::string objectName = groups.back().objectName;
                groups.emplace_back();
                groups.back().objectName = objectName;
            }
            if (record == "o") {
                std::getline(line >> std::ws, groups.back().objectName);
                groups.back().objectName = trim(groups.back().objectName);
            }
            groups.back().materialName.clear();
        } else if (record == "mtllib") {
            std::string libraryName;
            while (line >> libraryName) {
                if (!libraryName.empty() && libraryName.front() == '#') {
                    break;
                }
                materialLibraries.push_back(libraryName);
            }
        }
    }
    if (input.bad()) {
        throw std::runtime_error("Erro ao ler o arquivo OBJ: " + filename);
    }

    ImportedObjScene result;
    std::map<std::string, const Material*> materialsByName;
    loadMaterialLibraries(objPath, materialLibraries, result, materialsByName);

    std::vector<std::vector<std::vector<std::array<std::size_t, 3>>>>
        triangulatedGroups(groups.size());
    std::vector<bool> usedPositions(positions.size(), false);
    std::size_t totalTriangles = 0;
    for (std::size_t groupIndex = 0; groupIndex < groups.size(); ++groupIndex) {
        const ObjGroup& group = groups[groupIndex];
        auto& triangulatedFaces = triangulatedGroups[groupIndex];
        triangulatedFaces.reserve(group.faces.size());
        for (const Face& face : group.faces) {
            auto triangles = triangulate(face, positions, scale, filename);
            for (const auto& triangle : triangles) {
                for (std::size_t cornerIndex : triangle) {
                    usedPositions[face.corners[cornerIndex].position] = true;
                }
            }
            totalTriangles += triangles.size();
            triangulatedFaces.push_back(std::move(triangles));
        }
    }
    if (totalTriangles == 0) {
        throw std::runtime_error("O arquivo OBJ nao contem faces com area valida: " +
                                 filename);
    }

    Vector3 minimum(std::numeric_limits<float>::max(),
                    std::numeric_limits<float>::max(),
                    std::numeric_limits<float>::max());
    Vector3 maximum(std::numeric_limits<float>::lowest(),
                    std::numeric_limits<float>::lowest(),
                    std::numeric_limits<float>::lowest());
    for (std::size_t i = 0; i < positions.size(); ++i) {
        if (!usedPositions[i]) {
            continue;
        }
        const Vector3 converted(positions[i].x * scale,
                                positions[i].y * scale,
                                positions[i].z * scale);
        minimum.x = std::min(minimum.x, converted.x);
        minimum.y = std::min(minimum.y, converted.y);
        minimum.z = std::min(minimum.z, converted.z);
        maximum.x = std::max(maximum.x, converted.x);
        maximum.y = std::max(maximum.y, converted.y);
        maximum.z = std::max(maximum.z, converted.z);
    }

    // O chão é o grupo plano (sem altura) de maior área no plano XZ. Ele é levado
    // para y = 1, como pede o README. Sem chão, o menor y da cena vai para 1.
    float groundY = minimum.y;
    float groundArea = 0.0f;
    const float flatTolerance = 1e-4f * scale;
    for (std::size_t groupIndex = 0; groupIndex < groups.size(); ++groupIndex) {
        Vector3 low(std::numeric_limits<float>::max(), std::numeric_limits<float>::max(),
                    std::numeric_limits<float>::max());
        Vector3 high(std::numeric_limits<float>::lowest(),
                     std::numeric_limits<float>::lowest(),
                     std::numeric_limits<float>::lowest());
        for (std::size_t faceIndex = 0; faceIndex < groups[groupIndex].faces.size();
             ++faceIndex) {
            const Face& face = groups[groupIndex].faces[faceIndex];
            for (const auto& triangle : triangulatedGroups[groupIndex][faceIndex]) {
                for (std::size_t cornerIndex : triangle) {
                    const Vector3& point = positions[face.corners[cornerIndex].position];
                    low.x = std::min(low.x, point.x * scale);
                    low.y = std::min(low.y, point.y * scale);
                    low.z = std::min(low.z, point.z * scale);
                    high.x = std::max(high.x, point.x * scale);
                    high.y = std::max(high.y, point.y * scale);
                    high.z = std::max(high.z, point.z * scale);
                }
            }
        }
        const float area = (high.x - low.x) * (high.z - low.z);
        if (high.y >= low.y && high.y - low.y <= flatTolerance && area > groundArea) {
            groundArea = area;
            groundY = low.y;
        }
    }

    // Tudo o que ficar abaixo do chão está enterrado e não aparece. Esses pontos
    // sobem até um valor positivo pequeno, para manter o cenário no primeiro octante.
    constexpr float kMinCoordinate = 0.01f;
    const Vector3 offset(1.0f - minimum.x, 1.0f - groundY, 1.0f - minimum.z);
    result.minimum = {1.0f, std::max(minimum.y + offset.y, kMinCoordinate), 1.0f};
    result.maximum = maximum + offset;

    std::vector<const Material*> defaultByGroup(groups.size(), nullptr);
    std::map<std::string, std::size_t> objectGroupCounts;
    for (std::size_t i = 0; i < groups.size(); ++i) {
        if (!groups[i].objectName.empty() && !groups[i].faces.empty()) {
            ++objectGroupCounts[groups[i].objectName];
        }
        const auto found = materialsByName.find(groups[i].materialName);
        if (found != materialsByName.end()) {
            defaultByGroup[i] = found->second;
        } else {
            std::cerr << "Aviso: material '" << groups[i].materialName
                      << "' nao definido no MTL; usando material padrao.\n";
            defaultByGroup[i] = materialsByName["__default"];
        }
    }

    for (std::size_t groupIndex = 0; groupIndex < groups.size(); ++groupIndex) {
        const ObjGroup& group = groups[groupIndex];
        auto mesh = std::make_unique<Mesh>(defaultByGroup[groupIndex]);
        std::map<std::pair<std::size_t, std::size_t>, int> vertexIndices;

        const auto meshVertexIndex = [&](const FaceCorner& corner) {
            const std::pair<std::size_t, std::size_t> key{
                corner.position, corner.textureCoordinate
            };
            const auto existing = vertexIndices.find(key);
            if (existing != vertexIndices.end()) {
                return existing->second;
            }

            const Vector3& source = positions[corner.position];
            const TextureCoordinate uv =
                corner.textureCoordinate == noTextureCoordinate
                    ? TextureCoordinate{}
                    : textureCoordinates[corner.textureCoordinate];
            const int index = mesh->addVertex(
                {source.x * scale + offset.x,
                 std::max(source.y * scale + offset.y, kMinCoordinate),
                 source.z * scale + offset.z},
                uv.u, uv.v);
            vertexIndices.emplace(key, index);
            return index;
        };

        for (std::size_t faceIndex = 0; faceIndex < group.faces.size(); ++faceIndex) {
            const Face& face = group.faces[faceIndex];
            for (const auto& triangle : triangulatedGroups[groupIndex][faceIndex]) {
                const int first = meshVertexIndex(face.corners[triangle[0]]);
                const int second = meshVertexIndex(face.corners[triangle[1]]);
                const int third = meshVertexIndex(face.corners[triangle[2]]);
                try {
                    mesh->addTriangle(first, second, third);
                } catch (const std::exception& error) {
                    parseError(filename, face.line, error.what());
                }
            }
        }
        if (mesh->triangleCount() > 0) {
            const auto groupCount = objectGroupCounts.find(group.objectName);
            std::unique_ptr<Object> primitive;
            if (primitiveKind(group.objectName) != PrimitiveKind::None) {
                if (groupCount != objectGroupCounts.end() && groupCount->second == 1) {
                    primitive = makeAnalyticPrimitive(group.objectName, *mesh);
                } else {
                    std::cerr << "Aviso: '" << group.objectName
                              << "' foi dividido em varios grupos; mantendo como malha.\n";
                }
            }
            if (primitive) {
                result.objects.push_back(std::move(primitive));
            } else {
                result.objects.push_back(std::move(mesh));
            }
        }
    }

    return result;
}

ImportedObjScene loadObjSceneFitted(const std::string& filename, float footprint) {
    if (!std::isfinite(footprint) || footprint <= 0.0f) {
        throw std::invalid_argument("O tamanho do cenario deve ser positivo e finito");
    }

    // Primeira leitura só para medir; a escala é linear, então basta uma regra de três.
    const ImportedObjScene measured = loadObjScene(filename, 1.0f);
    const float size = std::max(measured.maximum.x - measured.minimum.x,
                                measured.maximum.z - measured.minimum.z);
    if (!(size > 0.0f) || !std::isfinite(size)) {
        throw std::runtime_error("O OBJ nao ocupa area no plano XZ: " + filename);
    }
    return loadObjScene(filename, footprint / size);
}
