#include "scene/ObjImporter.h"

#include "materials/Material.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {
struct TextureCoordinate {
    float u;
    float v;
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
    std::vector<Face> faces;
};

struct Point2 {
    double x;
    double y;
};

[[noreturn]] void parseError(const std::string& filename, std::size_t line,
                             const std::string& message) {
    throw std::runtime_error(filename + ":" + std::to_string(line) + ": " + message);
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

    FaceCorner corner{
        resolveIndex(positionToken, positionCount, filename, line),
        std::numeric_limits<std::size_t>::max()
    };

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

bool pointInTriangle(const Point2& point, const Point2& a, const Point2& b,
                     const Point2& c, double orientation, double epsilon) {
    return cross2(a, b, point) * orientation >= -epsilon &&
           cross2(b, c, point) * orientation >= -epsilon &&
           cross2(c, a, point) * orientation >= -epsilon;
}

std::vector<std::array<std::size_t, 3>> triangulate(
    const Face& face, const std::vector<Vector3>& positions,
    const std::string& filename) {
    std::vector<Vector3> points3d;
    points3d.reserve(face.corners.size());
    for (const FaceCorner& corner : face.corners) {
        const Vector3& source = positions[corner.position];
        points3d.emplace_back(source.x, source.z, source.y);
    }

    Vector3 normal;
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
    const int droppedAxis = absX >= absY && absX >= absZ ? 0
                          : absY >= absZ ? 1 : 2;

    std::vector<Point2> points2d;
    points2d.reserve(points3d.size());
    double coordinateScale = 1.0;
    for (const Vector3& point : points3d) {
        points2d.push_back(project(point, droppedAxis));
        coordinateScale = std::max(coordinateScale, std::fabs(points2d.back().x));
        coordinateScale = std::max(coordinateScale, std::fabs(points2d.back().y));
    }
    const double epsilon = 1e-12 * coordinateScale * coordinateScale;

    double area = 0.0;
    for (std::size_t i = 0; i < points2d.size(); ++i) {
        const Point2& current = points2d[i];
        const Point2& next = points2d[(i + 1) % points2d.size()];
        area += current.x * next.y - next.x * current.y;
    }
    if (std::fabs(area) <= epsilon) {
        parseError(filename, face.line, "face OBJ degenerada ou nao planar");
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
                    orientation <= epsilon) {
                continue;
            }

            bool containsAnotherCorner = false;
            for (std::size_t candidate : remaining) {
                if (candidate == previous || candidate == current || candidate == next) {
                    continue;
                }
                if (pointInTriangle(points2d[candidate], points2d[previous],
                                    points2d[current], points2d[next],
                                    orientation, epsilon)) {
                    containsAnotherCorner = true;
                    break;
                }
            }
            if (containsAnotherCorner) {
                continue;
            }

            triangles.push_back({previous, current, next});
            remaining.erase(remaining.begin() + static_cast<std::ptrdiff_t>(i));
            clippedEar = true;
            break;
        }

        if (!clippedEar) {
            parseError(filename, face.line,
                       "nao foi possivel triangular o poligono da face");
        }
    }
    triangles.push_back({remaining[0], remaining[1], remaining[2]});
    return triangles;
}

}

std::vector<std::unique_ptr<Mesh>> loadObjMeshes(const std::string& filename,
                                                 const Material* material) {
    std::ifstream input(filename);
    if (!input) {
        throw std::runtime_error("Nao foi possivel abrir o arquivo OBJ: " + filename);
    }

    std::vector<Vector3> positions;
    std::vector<TextureCoordinate> textureCoordinates;
    std::vector<ObjGroup> groups(1);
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
            TextureCoordinate coordinate{0.0f, 0.0f};
            if (!(line >> coordinate.u)) {
                parseError(filename, lineNumber, "coordenada de textura OBJ invalida");
            }
            line >> coordinate.v;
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
        } else if (record == "o" || record == "g") {
            if (!groups.back().faces.empty()) {
                groups.emplace_back();
            }
        }
    }

    if (input.bad()) {
        throw std::runtime_error("Erro ao ler o arquivo OBJ: " + filename);
    }

    positions.shrink_to_fit();
    textureCoordinates.shrink_to_fit();
    groups.erase(std::remove_if(groups.begin(), groups.end(),
                                [](const ObjGroup& group) {
                                    return group.faces.empty();
                                }),
                 groups.end());
    if (groups.empty() || positions.empty()) {
        throw std::runtime_error("O arquivo OBJ nao contem malhas triangulaveis: " +
                                 filename);
    }

    Vector3 minimum(std::numeric_limits<float>::max(),
                    std::numeric_limits<float>::max(),
                    std::numeric_limits<float>::max());
    for (const Vector3& position : positions) {
        minimum.x = std::min(minimum.x, position.x);
        minimum.y = std::min(minimum.y, position.z);
        minimum.z = std::min(minimum.z, position.y);
    }
    const Vector3 offset(1.0f - minimum.x, 1.0f - minimum.y, 1.0f - minimum.z);

    std::vector<std::unique_ptr<Mesh>> meshes;
    meshes.reserve(groups.size());
    for (const ObjGroup& group : groups) {
        auto mesh = std::make_unique<Mesh>(material);
        std::map<std::pair<std::size_t, std::size_t>, int> vertexIndices;

        const auto meshVertexIndex = [&](const FaceCorner& corner) {
            const std::size_t textureIndex = corner.textureCoordinate;
            const std::pair<std::size_t, std::size_t> key{
                corner.position, textureIndex
            };
            const auto existing = vertexIndices.find(key);
            if (existing != vertexIndices.end()) {
                return existing->second;
            }

            const Vector3& source = positions[corner.position];
            const TextureCoordinate uv =
                textureIndex == std::numeric_limits<std::size_t>::max()
                    ? TextureCoordinate{0.0f, 0.0f}
                    : textureCoordinates[textureIndex];
            const int index = mesh->addVertex(
                {source.x + offset.x, source.z + offset.y, source.y + offset.z},
                uv.u, uv.v);
            vertexIndices.emplace(key, index);
            return index;
        };

        for (const Face& face : group.faces) {
            for (const std::array<std::size_t, 3>& triangle :
                 triangulate(face, positions, filename)) {
                const int first = meshVertexIndex(face.corners[triangle[0]]);
                const int second = meshVertexIndex(face.corners[triangle[1]]);
                const int third = meshVertexIndex(face.corners[triangle[2]]);
                try {
                    mesh->addTriangle(first, third, second);
                } catch (const std::exception& error) {
                    parseError(filename, face.line, error.what());
                }
            }
        }
        meshes.push_back(std::move(mesh));
    }

    return meshes;
}
