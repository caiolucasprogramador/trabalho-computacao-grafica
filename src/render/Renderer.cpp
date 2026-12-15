#include "render/Renderer.h"

#include "core/HitRecord.h"
#include "lights/Lighting.h"

#include <algorithm>
#include <atomic>
#include <fstream>
#include <stdexcept>
#include <thread>

namespace {

// Cor do fundo (onde o raio não acerta nada): azul-claro de céu de dia.
const Color kBackground(178.0f / 255.0f, 205.0f / 255.0f, 230.0f / 255.0f);

unsigned char toByte(float channel) {
    return static_cast<unsigned char>(255.0f * std::clamp(channel, 0.0f, 1.0f) + 0.5f);
}

// Cor vista por um raio, já limitada a [0, 1] em cada canal.
// seen recebe o objeto atingido (nullptr se o raio foi para o céu).
Color traceColor(const Scene& scene, const Ray& ray, const Object*& seen) {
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

    seen = hit ? best.object : nullptr;
    if (!hit || best.material == nullptr) {
        return kBackground;
    }
    const Color color = Lighting::shade(best, ray.direction * -1.0f, scene.lights(),
                                        scene.objects());
    return Color(std::clamp(color.r, 0.0f, 1.0f), std::clamp(color.g, 0.0f, 1.0f),
                 std::clamp(color.b, 0.0f, 1.0f));
}

// Antisserrilhado: média de 4 raios em uma grade 2 x 2 dentro do pixel (px, py).
// Truque para não mudar a câmera: numa imagem com o dobro da largura e da altura,
// os pixels (2px, 2py), (2px + 1, 2py), (2px, 2py + 1) e (2px + 1, 2py + 1) cobrem
// exatamente o pixel (px, py) da imagem normal, um em cada quarto dele.
// seen fica com o objeto do primeiro dos 4 raios.
Color pixelColor(const Scene& scene, const Camera& camera, int px, int py, int width,
                 int height, const Object*& seen) {
    Color sum;
    for (int sy = 0; sy < 2; ++sy) {
        for (int sx = 0; sx < 2; ++sx) {
            const Ray ray = camera.generateRay(2 * px + sx, 2 * py + sy, 2 * width, 2 * height);
            const Object* object = nullptr;
            sum = sum + traceColor(scene, ray, object);
            if (sx == 0 && sy == 0) {
                seen = object;
            }
        }
    }
    return sum * 0.25f;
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
                       int step, std::vector<const Object*>* hitObjects) {
    if (width <= 0 || height <= 0 || step <= 0) {
        throw std::invalid_argument("Renderer: largura, altura e passo devem ser positivos");
    }

    Image image;
    image.width = width;
    image.height = height;
    image.pixels.assign(static_cast<std::size_t>(width) * height * 3, 0);
    if (hitObjects != nullptr) {
        hitObjects->assign(static_cast<std::size_t>(width) * height, nullptr);
    }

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
                // Imagem final (step = 1): 4 raios por pixel. Blocos: um raio no centro.
                Color pixel;
                const Object* seen = nullptr;
                if (step == 1) {
                    pixel = pixelColor(scene, camera, x0, y0, width, height, seen);
                } else {
                    const int px = std::min(x0 + step / 2, width - 1);
                    const int py = std::min(y0 + step / 2, height - 1);
                    pixel = traceColor(scene, camera.generateRay(px, py, width, height), seen);
                }
                const unsigned char color[3] = {toByte(pixel.r), toByte(pixel.g),
                                                toByte(pixel.b)};
                for (int y = y0; y < y1; ++y) {
                    for (int x = x0; x < x1; ++x) {
                        std::copy(color, color + 3,
                                  &image.pixels[(static_cast<std::size_t>(y) * width + x) * 3]);
                        if (hitObjects != nullptr) {
                            (*hitObjects)[static_cast<std::size_t>(y) * width + x] = seen;
                        }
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
