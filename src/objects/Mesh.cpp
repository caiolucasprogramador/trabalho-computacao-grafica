#include "objects/Mesh.h"

#include <cmath>
#include <stdexcept>

Mesh::Mesh(const Material* material) {
    material_ = material;
}

int Mesh::addVertex(const Vector3& position, float u, float v) {
    Vertex novo;
    novo.position = position;
    novo.u = u;
    novo.v = v;
    vertices_.push_back(novo);

    // O novo vértice é o último da lista.
    return (int)vertices_.size() - 1;
}

void Mesh::addTriangle(int i1, int i2, int i3) {
    int total = (int)vertices_.size();
    if (i1 < 0 || i1 >= total || i2 < 0 || i2 >= total || i3 < 0 || i3 >= total) {
        throw std::invalid_argument("Mesh: índice de vértice inexistente");
    }
    if (i1 == i2 || i1 == i3 || i2 == i3) {
        throw std::invalid_argument("Mesh: o triângulo tem vértices repetidos");
    }

    // Se os três pontos estão numa mesma reta, o "triângulo" tem área zero
    // e não define um plano. O produto vetorial dos dois lados mede isso:
    // o tamanho dele é o dobro da área do triângulo.
    Vector3 lado1 = vertices_[i2].position - vertices_[i1].position;
    Vector3 lado2 = vertices_[i3].position - vertices_[i1].position;
    if (lado1.cross(lado2).length() == 0.0f) {
        throw std::invalid_argument("Mesh: os três vértices estão numa mesma reta");
    }

    Triangle tri;
    tri.i1 = i1;
    tri.i2 = i2;
    tri.i3 = i3;
    triangles_.push_back(tri);
}

void Mesh::addQuad(int i1, int i2, int i3, int i4) {
    // Cortamos o quadrilátero pela diagonal que liga i1 a i3.
    // Os dois triângulos continuam no sentido anti-horário.
    addTriangle(i1, i2, i3);
    addTriangle(i1, i3, i4);
}

bool Mesh::intersect(const Ray& ray, float tMin, float tMax, HitRecord& hit) const {
    // Testamos todos os triângulos. Como no cilindro, sempre que um acerta
    // diminuímos tMax para o t dele: no fim, fica o triângulo mais próximo.
    bool acertou = false;

    for (int i = 0; i < (int)triangles_.size(); i++) {
        if (intersectTriangle(ray, triangles_[i], tMin, tMax, hit)) {
            acertou = true;
            tMax = hit.t;
        }
    }

    if (acertou) {
        hit.material = material_;
        hit.object = this;
    }
    return acertou;
}

bool Mesh::intersectTriangle(const Ray& ray, const Triangle& tri, float tMin,
                             float tMax, HitRecord& hit) const {
    const Vertex& v1 = vertices_[tri.i1];
    const Vertex& v2 = vertices_[tri.i2];
    const Vertex& v3 = vertices_[tri.i3];
    Vector3 p1 = v1.position;
    Vector3 p2 = v2.position;
    Vector3 p3 = v3.position;

    // ---- Passo 1: interseção com o plano do triângulo ----
    // Os dois lados que saem de P1 estão no plano, então o produto vetorial
    // deles é perpendicular ao plano: é a normal. Pela regra da mão direita,
    // com os vértices em sentido anti-horário ela aponta para fora.
    Vector3 r1 = p2 - p1;
    Vector3 r2 = p3 - p1;
    Vector3 N = r1.cross(r2);   // |N| = 2 * área do triângulo
    Vector3 n = N.normalized();

    // Mesma conta do Plane: t = ((P1 - O) . n) / (D . n)
    float denominador = ray.direction.dot(n);
    if (std::fabs(denominador) < 1e-6f) {
        return false;  // raio paralelo ao triângulo
    }
    float t = (p1 - ray.origin).dot(n) / denominador;
    if (t <= tMin || t >= tMax) {
        return false;
    }
    Vector3 p = ray.at(t);

    // ---- Passo 2: o ponto P está dentro do triângulo? ----
    // Ligando P aos três vértices, o triângulo se divide em três triângulos
    // menores. O peso de cada vértice (coordenada baricêntrica) é a área do
    // triângulo menor que fica do lado OPOSTO a ele, dividida pela área total:
    //   c1 = área(P, P2, P3) / área(P1, P2, P3)   e assim por diante.
    // Calculamos as áreas com o produto vetorial e o produto escalar com n.
    // Assim a área ganha um sinal: positiva se P está do lado de dentro
    // daquela aresta, negativa se está do lado de fora.
    // P está dentro do triângulo quando os três pesos são >= 0
    // (e, quando está dentro, c1 + c2 + c3 = 1).
    float areaTotal = N.dot(n);  // dobro da área; o "dobro" some na divisão
    float c1 = (p2 - p).cross(p3 - p).dot(n) / areaTotal;
    float c2 = (p3 - p).cross(p1 - p).dot(n) / areaTotal;
    float c3 = (p1 - p).cross(p2 - p).dot(n) / areaTotal;
    if (c1 < 0.0f || c2 < 0.0f || c3 < 0.0f) {
        return false;
    }

    hit.t = t;
    hit.point = p;

    // Como no Plane, a normal devolvida aponta para o lado de onde o raio veio.
    // Assim uma parede feita de um quadrilátero só aparece iluminada dos dois lados.
    if (denominador < 0.0f) {
        hit.normal = n;
    } else {
        hit.normal = -n;
    }

    // ---- Passo 3: coordenadas de textura ----
    // Usamos os mesmos pesos para misturar o u e o v dos três vértices.
    // Perto de P1, quase tudo vem de P1; no meio, os três contribuem.
    float u = c1 * v1.u + c2 * v2.u + c3 * v3.u;
    float v = c1 * v1.v + c2 * v2.v + c3 * v3.v;

    // Se os vértices usam valores fora de [0, 1], a textura se repete:
    // ficamos só com a parte depois da vírgula (como no Plane).
    if (u < 0.0f || u > 1.0f) {
        u = u - std::floor(u);
    }
    if (v < 0.0f || v > 1.0f) {
        v = v - std::floor(v);
    }
    hit.u = u;
    hit.v = v;
    return true;
}
