#include "render/Renderer.h"

#include "core/HitRecord.h"
#include "lights/Lighting.h"

#include <algorithm>
#include <atomic>
#include <fstream>
#include <stdexcept>
#include <thread>

namespace {

constexpr unsigned char kBackground[3] = {25, 25, 35};

unsigned char toByte(float channel) {
    return static_cast<unsigned char>(255.0f * std::clamp(channel, 0.0f, 1.0f) + 0.5f);
}

void shadePixel(const Scene& scene, const Ray& ray, unsigned char* out) {
    HitRecord best;
    float tMax = 1e9f;
    bool hit = false;
    for (const Object* object : scene.objects()) {
        HitRecord candidate;
        if (object->intersect(ray, 1e-4f, tMax, candidate)) {
            best = candidate;
            tMax = candidate.t;
            hit = true;
        }
    }

    if (!hit || best.material == nullptr) {
        std::copy(kBackground, kBackground + 3, out);
        return;
    }
    const Color color = Lighting::shade(best, ray.direction * -1.0f, scene.lights(),
                                        scene.objects());
    out[0] = toByte(color.r);
    out[1] = toByte(color.g);
    out[2] = toByte(color.b);
}

}  // namespace

bool Image::savePpm(const std::string& path) const {
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        return false;
    }
    file << "P6\n" << width << ' ' << height << "\n255\n";
    file.write(reinterpret_cast<const char*>(pixels.data()),
               static_cast<std::streamsize>(pixels.size()));
    return static_cast<bool>(file);
}

Image Renderer::render(const Scene& scene, const Camera& camera, int width, int height,
                       int step) {
    if (width <= 0 || height <= 0 || step <= 0) {
        throw std::invalid_argument("Renderer: largura, altura e passo devem ser positivos");
    }

    Image image;
    image.width = width;
    image.height = height;
    image.pixels.assign(static_cast<std::size_t>(width) * height * 3, 0);

    const int blockRows = (height + step - 1) / step;
    std::atomic<int> nextBlockRow{0};

    // Cada thread pega a próxima faixa de blocos livre: as faixas pesadas (com mais
    // objetos) ficam espalhadas entre as threads.
    auto work = [&]() {
        for (int blockRow = nextBlockRow++; blockRow < blockRows; blockRow = nextBlockRow++) {
            const int y0 = blockRow * step;
            const int y1 = std::min(y0 + step, height);
            for (int x0 = 0; x0 < width; x0 += step) {
                const int x1 = std::min(x0 + step, width);
                // O raio passa pelo centro do bloco.
                const int px = std::min(x0 + step / 2, width - 1);
                const int py = std::min(y0 + step / 2, height - 1);
                unsigned char color[3];
                shadePixel(scene, camera.generateRay(px, py, width, height), color);
                for (int y = y0; y < y1; ++y) {
                    for (int x = x0; x < x1; ++x) {
                        std::copy(color, color + 3,
                                  &image.pixels[(static_cast<std::size_t>(y) * width + x) * 3]);
                    }
                }
            }
        }
    };

    const unsigned threadCount = std::max(1u, std::thread::hardware_concurrency());
    std::vector<std::thread> threads;
    for (unsigned i = 1; i < threadCount; ++i) {
        threads.emplace_back(work);
    }
    work();
    for (std::thread& thread : threads) {
        thread.join();
    }
    return image;
}
