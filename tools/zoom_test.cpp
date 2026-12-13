// Teste manual da câmera: renderiza uma esfera com vários níveis de zoom.
// Fica fora de src/ para não entrar no executável principal (o CMake compila src/*.cpp).
// Compilar e rodar, a partir da raiz do projeto:
//   g++ -std=c++17 -Iinclude tools/zoom_test.cpp src/camera/Camera.cpp -o zoom_test
//   ./zoom_test   (gera zoom_normal.ppm, zoom_in.ppm e zoom_out.ppm)
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>

#include "camera/Camera.h"

namespace {

constexpr int kSize = 500;

// Retorna o t da primeira interseção à frente do raio, ou um valor negativo.
float intersectSphere(const Ray& ray, const Vector3& center, float radius) {
    const Vector3 oc = ray.origin - center;
    const float b = oc.dot(ray.direction);
    const float delta = b * b - (oc.dot(oc) - radius * radius);
    return delta < 0.0f ? -1.0f : -b - std::sqrt(delta);
}

void render(const Camera& camera, const std::string& path) {
    const Vector3 center(0.0f, 0.0f, 0.0f);
    const float radius = 1.0f;
    const Vector3 toLight = Vector3(1.0f, 1.0f, 1.0f).normalized();

    std::ofstream file(path, std::ios::binary);
    file << "P6\n" << kSize << ' ' << kSize << "\n255\n";

    for (int py = 0; py < kSize; ++py) {
        for (int px = 0; px < kSize; ++px) {
            const Ray ray = camera.generateRay(px, py, kSize, kSize);
            const float t = intersectSphere(ray, center, radius);

            unsigned char color[3] = {30, 30, 40};
            if (t > 0.0f) {
                const Vector3 normal = (ray.at(t) - center).normalized();
                const float light = 0.2f + 0.8f * std::max(0.0f, normal.dot(toLight));
                color[0] = static_cast<unsigned char>(230.0f * light);
                color[1] = static_cast<unsigned char>(120.0f * light);
                color[2] = static_cast<unsigned char>(40.0f * light);
            }
            file.write(reinterpret_cast<const char*>(color), 3);
        }
    }

    if (!file) {
        std::cerr << "Erro ao gravar " << path << '\n';
    } else {
        std::cout << "Gerado: " << path << '\n';
    }
}

}  // namespace

int main() {
    const Camera base(Vector3(0.0f, 0.0f, 5.0f), Vector3(0.0f, 0.0f, 0.0f),
                      Vector3(0.0f, 1.0f, 0.0f), 2.0f, {-1.0f, 1.0f, -1.0f, 1.0f});
    render(base, "zoom_normal.ppm");

    Camera zoomIn = base;
    zoomIn.zoom(2.0f);
    render(zoomIn, "zoom_in.ppm");

    Camera zoomOut = base;
    zoomOut.zoom(0.5f);
    render(zoomOut, "zoom_out.ppm");
}
