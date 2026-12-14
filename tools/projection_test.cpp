// Teste manual das projeções da câmera (itens 3.1, 3.1.2, 3.2 e 3.3).
// Fica fora de src/ para não entrar no executável principal (o CMake compila src/*.cpp).
//
// Compilar e rodar, a partir da raiz do projeto:
//   g++ -std=c++17 -Iinclude tools/projection_test.cpp src/camera/Camera.cpp src/camera/ViewPresets.cpp -o projection_test
//   ./projection_test
//
// Faz duas coisas:
//   1. Conferências numéricas (imprime OK ou FALHOU e devolve 1 se algo falhar).
//   2. Gera imagens .ppm: esferas em perspectiva e ortográfica, e uma grade de cubos
//      em perspectiva (1, 2 e 3 pontos de fuga), ortográfica, cavaleira e cabinet.
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "camera/Camera.h"
#include "camera/ViewPresets.h"

namespace {

constexpr int kSize = 500;
constexpr float kPi = 3.14159265f;

// ---------------------------------------------------------------- conferências

int failures = 0;

void check(bool condition, const std::string& what) {
    std::cout << (condition ? "  OK     " : "  FALHOU ") << what << '\n';
    if (!condition) {
        ++failures;
    }
}

bool near(float a, float b, float tolerance = 1e-3f) {
    return std::fabs(a - b) <= tolerance;
}

// Onde o ponto P aparece na janela, para câmeras de raios paralelos (ortográfica e
// oblíqua). A janela é lida no plano de At: o raio de coordenadas (x, y) passa por
// (x, y, -D) em coordenadas da câmera, com D a distância entre Eye e At.
// Resolve P = (x, y, -D) + tau * direção.
struct Apparent {
    float x;
    float y;
};

Apparent apparentParallel(const Camera& camera, const Vector3& point) {
    const Vector3 d = camera.generateRay(0, 0, 100, 100).direction;
    const Vector3 rel = point - camera.eye();
    const float a = rel.dot(camera.u());
    const float b = rel.dot(camera.v());
    const float c = rel.dot(camera.w());
    const float dx = d.dot(camera.u());
    const float dy = d.dot(camera.v());
    const float dz = d.dot(camera.w());
    const float distance = (camera.eye() - camera.at()).length();
    const float tau = (c + distance) / dz;
    return {a - tau * dx, b - tau * dy};
}

Camera baseCamera() {
    return Camera(Vector3(0.0f, 0.0f, 10.0f), Vector3(0.0f, 0.0f, 0.0f),
                  Vector3(0.0f, 1.0f, 0.0f), 6.0f, {-6.0f, 6.0f, -6.0f, 6.0f});
}

int countConvergingAxes(const Camera& camera) {
    // Um eixo tem ponto de fuga se não for paralelo ao plano da imagem (componente em w).
    int count = 0;
    for (const Vector3& axis : {Vector3(1, 0, 0), Vector3(0, 1, 0), Vector3(0, 0, 1)}) {
        if (std::fabs(axis.dot(camera.w())) > 1e-4f) {
            ++count;
        }
    }
    return count;
}

template <typename Function>
bool throwsInvalidArgument(Function function) {
    try {
        function();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

void runChecks() {
    std::cout << "Oblíqua\n";
    {
        Camera cabinet = baseCamera();
        cabinet.setCabinet(kPi / 4.0f);
        // Profundidade 4 além do plano de At (At em z = 0; o ponto está em z = -4).
        const Apparent shifted = apparentParallel(cabinet, Vector3(0.0f, 0.0f, -4.0f));
        check(near(shifted.x, 1.4142f) && near(shifted.y, 1.4142f),
              "cabinet 45 graus: ponto a profundidade 4 aparece deslocado (1,414; 1,414)");

        Camera cavalier = baseCamera();
        cavalier.setCavalier(kPi / 4.0f);
        const Apparent full = apparentParallel(cavalier, Vector3(0.0f, 0.0f, -4.0f));
        check(near(full.x, 2.8284f) && near(full.y, 2.8284f),
              "cavaleira 45 graus: a profundidade não é reduzida (2,828; 2,828)");

        // A face voltada para a câmera (plano z constante) não pode ser deformada.
        const Apparent p0 = apparentParallel(cabinet, Vector3(1.0f, 1.0f, -4.0f));
        const Apparent px = apparentParallel(cabinet, Vector3(3.0f, 1.0f, -4.0f));
        const Apparent py = apparentParallel(cabinet, Vector3(1.0f, 3.0f, -4.0f));
        check(near(px.x - p0.x, 2.0f) && near(px.y - p0.y, 0.0f) &&
                  near(py.x - p0.x, 0.0f) && near(py.y - p0.y, 2.0f),
              "a face frontal continua um quadrado exato (lado 2)");

        Camera sideways = baseCamera();
        sideways.setOblique(0.0f, 1.0f);
        const Apparent right = apparentParallel(sideways, Vector3(0.0f, 0.0f, -4.0f));
        check(near(right.x, 4.0f) && near(right.y, 0.0f),
              "ângulo 0: a profundidade vai para a direita");

        const Apparent onPlane = apparentParallel(cabinet, Vector3(2.0f, 3.0f, 0.0f));
        check(near(onPlane.x, 2.0f) && near(onPlane.y, 3.0f),
              "um ponto no plano de At não é deslocado");
        const Apparent inFront = apparentParallel(cabinet, Vector3(0.0f, 0.0f, 4.0f));
        check(near(inFront.x, -1.4142f) && near(inFront.y, -1.4142f),
              "um ponto à frente do plano de At é deslocado para o outro lado");

        check(throwsInvalidArgument([] { baseCamera().setOblique(0.5f, 0.0f); }),
              "escala de profundidade zero lança invalid_argument");
    }

    std::cout << "Ortográfica\n";
    {
        Camera ortho = baseCamera();
        ortho.setProjection(Projection::Orthographic);
        const Apparent near1 = apparentParallel(ortho, Vector3(2.0f, 1.0f, 8.0f));
        const Apparent far1 = apparentParallel(ortho, Vector3(2.0f, 1.0f, -20.0f));
        check(near(near1.x, far1.x) && near(near1.y, far1.y),
              "mesma posição na janela, em profundidades diferentes");
        const Ray ray = ortho.generateRay(10, 20, kSize, kSize);
        check(near(ray.direction.z, -1.0f), "a direção do raio é a visada (-w)");
    }

    std::cout << "Perspectiva\n";
    {
        const Camera persp = baseCamera();
        const Ray a = persp.generateRay(0, 0, kSize, kSize);
        const Ray b = persp.generateRay(kSize - 1, kSize - 1, kSize, kSize);
        check(near(a.origin.z, 10.0f) && near(b.origin.z, 10.0f),
              "todos os raios saem do Eye");
        check(throwsInvalidArgument([&] { persp.generateRay(0, 0, 0, 100); }),
              "largura zero lança invalid_argument");
        check(throwsInvalidArgument([&] { persp.generateRay(0, 0, 100, -1); }),
              "altura negativa lança invalid_argument");
    }

    std::cout << "Pontos de fuga\n";
    {
        const Vector3 target(0.0f, 0.0f, 0.0f);
        check(countConvergingAxes(ViewPresets::onePoint(target, 20.0f)) == 1,
              "vista de 1 ponto: um eixo converge");
        check(countConvergingAxes(ViewPresets::twoPoint(target, 20.0f)) == 2,
              "vista de 2 pontos: dois eixos convergem");
        check(countConvergingAxes(ViewPresets::threePoint(target, 20.0f)) == 3,
              "vista de 3 pontos: três eixos convergem");
        const Camera one = ViewPresets::onePoint(target, 20.0f);
        check(near((one.eye() - target).length(), 20.0f), "a distância até o alvo é respeitada");
        check(throwsInvalidArgument([&] { ViewPresets::onePoint(target, 0.0f); }),
              "distância zero lança invalid_argument");
    }
}

// ---------------------------------------------------------------------- imagens

struct Box {
    Vector3 min;
    Vector3 max;
};

// Interseção raio x caixa alinhada aos eixos (método das lâminas).
// Devolve t, a normal da face e a distância do ponto à aresta mais próxima.
bool intersectBox(const Ray& ray, const Box& box, float& tHit, Vector3& normal,
                  float& edgeDistance) {
    float tNear = -1e30f;
    float tFar = 1e30f;
    int axisNear = 0;
    float signNear = 1.0f;
    const float origin[3] = {ray.origin.x, ray.origin.y, ray.origin.z};
    const float dir[3] = {ray.direction.x, ray.direction.y, ray.direction.z};
    const float lo[3] = {box.min.x, box.min.y, box.min.z};
    const float hi[3] = {box.max.x, box.max.y, box.max.z};

    for (int axis = 0; axis < 3; ++axis) {
        if (std::fabs(dir[axis]) < 1e-9f) {
            if (origin[axis] < lo[axis] || origin[axis] > hi[axis]) {
                return false;
            }
            continue;
        }
        float t1 = (lo[axis] - origin[axis]) / dir[axis];
        float t2 = (hi[axis] - origin[axis]) / dir[axis];
        float sign = -1.0f;
        if (t1 > t2) {
            std::swap(t1, t2);
            sign = 1.0f;
        }
        if (t1 > tNear) {
            tNear = t1;
            axisNear = axis;
            signNear = sign;
        }
        tFar = std::min(tFar, t2);
        if (tNear > tFar) {
            return false;
        }
    }
    if (tFar < 0.0f || tNear < 1e-4f) {
        return false;
    }

    tHit = tNear;
    float n[3] = {0.0f, 0.0f, 0.0f};
    n[axisNear] = signNear;
    normal = Vector3(n[0], n[1], n[2]);

    // Distância (em unidades do mundo) até a aresta mais próxima da face atingida.
    const Vector3 p = ray.at(tNear);
    const float point[3] = {p.x, p.y, p.z};
    edgeDistance = 1e30f;
    for (int axis = 0; axis < 3; ++axis) {
        if (axis != axisNear) {
            edgeDistance = std::min({edgeDistance, point[axis] - lo[axis], hi[axis] - point[axis]});
        }
    }
    return true;
}

// Grade 3 x 3 x 3 de cubos: as arestas paralelas mostram bem a convergência.
std::vector<Box> cubeGrid() {
    std::vector<Box> boxes;
    const float size = 1.6f;
    const float spacing = 3.0f;
    for (int i = -1; i <= 1; ++i) {
        for (int j = -1; j <= 1; ++j) {
            for (int k = -1; k <= 1; ++k) {
                const Vector3 c(i * spacing, j * spacing, k * spacing);
                boxes.push_back({c - Vector3(size / 2, size / 2, size / 2),
                                 c + Vector3(size / 2, size / 2, size / 2)});
            }
        }
    }
    return boxes;
}

void renderCubes(const Camera& camera, const std::string& path) {
    const std::vector<Box> boxes = cubeGrid();
    const Vector3 toLight = Vector3(0.4f, 1.0f, 0.7f).normalized();

    std::ofstream file(path, std::ios::binary);
    file << "P6\n" << kSize << ' ' << kSize << "\n255\n";
    for (int py = 0; py < kSize; ++py) {
        for (int px = 0; px < kSize; ++px) {
            const Ray ray = camera.generateRay(px, py, kSize, kSize);
            float best = 1e30f;
            Vector3 bestNormal;
            float bestEdge = 0.0f;
            bool hit = false;
            for (const Box& box : boxes) {
                float t = 0.0f;
                Vector3 normal;
                float edge = 0.0f;
                if (intersectBox(ray, box, t, normal, edge) && t < best) {
                    best = t;
                    bestNormal = normal;
                    bestEdge = edge;
                    hit = true;
                }
            }
            unsigned char color[3] = {235, 235, 240};  // fundo claro
            if (hit) {
                const float light = 0.35f + 0.65f * std::max(0.0f, bestNormal.dot(toLight));
                float r = 70.0f * light;
                float g = 130.0f * light;
                float b = 220.0f * light;
                if (bestEdge < 0.07f) {  // contorno escuro nas arestas
                    r = g = b = 15.0f;
                }
                color[0] = static_cast<unsigned char>(r);
                color[1] = static_cast<unsigned char>(g);
                color[2] = static_cast<unsigned char>(b);
            }
            file.write(reinterpret_cast<const char*>(color), 3);
        }
    }
    std::cout << "Gerado: " << path << '\n';
}

struct Sphere {
    Vector3 center;
    float radius;
};

float intersectSphere(const Ray& ray, const Sphere& sphere) {
    const Vector3 oc = ray.origin - sphere.center;
    const float b = oc.dot(ray.direction);
    const float delta = b * b - (oc.dot(oc) - sphere.radius * sphere.radius);
    return delta < 0.0f ? -1.0f : -b - std::sqrt(delta);
}

// Três esferas iguais em profundidades diferentes.
void renderSpheres(const Camera& camera, const std::string& path) {
    const Sphere spheres[] = {
        {Vector3(-3.0f, 0.0f, 4.0f), 1.0f},
        {Vector3(0.0f, 0.0f, -2.0f), 1.0f},
        {Vector3(3.0f, 0.0f, -8.0f), 1.0f},
    };
    const Vector3 toLight = Vector3(1.0f, 1.0f, 1.0f).normalized();

    std::ofstream file(path, std::ios::binary);
    file << "P6\n" << kSize << ' ' << kSize << "\n255\n";
    for (int py = 0; py < kSize; ++py) {
        for (int px = 0; px < kSize; ++px) {
            const Ray ray = camera.generateRay(px, py, kSize, kSize);
            float nearest = 1e30f;
            const Sphere* hit = nullptr;
            for (const Sphere& sphere : spheres) {
                const float t = intersectSphere(ray, sphere);
                if (t > 0.0f && t < nearest) {
                    nearest = t;
                    hit = &sphere;
                }
            }
            unsigned char color[3] = {30, 30, 40};
            if (hit != nullptr) {
                const Vector3 normal = (ray.at(nearest) - hit->center).normalized();
                const float light = 0.2f + 0.8f * std::max(0.0f, normal.dot(toLight));
                color[0] = static_cast<unsigned char>(230.0f * light);
                color[1] = static_cast<unsigned char>(120.0f * light);
                color[2] = static_cast<unsigned char>(40.0f * light);
            }
            file.write(reinterpret_cast<const char*>(color), 3);
        }
    }
    std::cout << "Gerado: " << path << '\n';
}

void renderImages() {
    Camera spheresView(Vector3(0.0f, 0.0f, 12.0f), Vector3(0.0f, 0.0f, 0.0f),
                       Vector3(0.0f, 1.0f, 0.0f), 6.0f, {-6.0f, 6.0f, -6.0f, 6.0f});
    renderSpheres(spheresView, "projecao_perspectiva.ppm");
    spheresView.setProjection(Projection::Orthographic);
    renderSpheres(spheresView, "projecao_ortografica.ppm");

    const Vector3 target(0.0f, 0.0f, 0.0f);
    renderCubes(ViewPresets::onePoint(target, 24.0f), "vista_1_ponto.ppm");
    renderCubes(ViewPresets::twoPoint(target, 24.0f), "vista_2_pontos.ppm");
    renderCubes(ViewPresets::threePoint(target, 24.0f), "vista_3_pontos.ppm");

    // Ortográfica e oblíquas olhando de frente, com a janela medida em unidades do mundo.
    Camera front(Vector3(0.0f, 0.0f, 24.0f), target, Vector3(0.0f, 1.0f, 0.0f), 2.0f,
                 {-8.0f, 8.0f, -8.0f, 8.0f});
    front.setProjection(Projection::Orthographic);
    renderCubes(front, "vista_ortografica.ppm");
    front.setCavalier(kPi / 4.0f);
    renderCubes(front, "vista_cavaleira.ppm");
    front.setCabinet(kPi / 4.0f);
    renderCubes(front, "vista_cabinet.ppm");
}

}  // namespace

int main() {
    runChecks();
    std::cout << (failures == 0 ? "\nTodas as conferências passaram.\n"
                                : "\nHá conferências que falharam.\n");
    renderImages();
    return failures == 0 ? 0 : 1;
}
