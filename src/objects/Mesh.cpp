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

    // Atualiza a caixa envolvente. O primeiro vértice é a caixa inteira;
    // depois, cada coordenada só aumenta a caixa se passar do limite atual.
    if (vertices_.size() == 1) {
        boxMin_ = position;
        boxMax_ = position;
    } else {
        if (position.x < boxMin_.x) boxMin_.x = position.x;
        if (position.y < boxMin_.y) boxMin_.y = position.y;
        if (position.z < boxMin_.z) boxMin_.z = position.z;
        if (position.x > boxMax_.x) boxMax_.x = position.x;
        if (position.y > boxMax_.y) boxMax_.y = position.y;
        if (position.z > boxMax_.z) boxMax_.z = position.z;
    }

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

void Mesh::addRectangle(const Vector3& a, const Vector3& b, const Vector3& c,
                        const Vector3& d, float tileWidth, float tileHeight) {
    if (tileWidth <= 0.0f || tileHeight <= 0.0f) {
        throw std::invalid_argument("Mesh: o tamanho da textura deve ser positivo");
    }

    // Largura = tamanho do lado a -> b; altura = tamanho do lado a -> d.
    // Dividindo pelo tamanho de uma cópia da textura, sabemos quantas cópias cabem.
    // Ex.: largura 6 e tileWidth 3 -> u vai de 0 a 2 (a imagem aparece 2 vezes).
    float repeticoesU = (b - a).length() / tileWidth;
    float repeticoesV = (d - a).length() / tileHeight;

    int ia = addVertex(a, 0.0f, 0.0f);
    int ib = addVertex(b, repeticoesU, 0.0f);
    int ic = addVertex(c, repeticoesU, repeticoesV);
    int id = addVertex(d, 0.0f, repeticoesV);
    addQuad(ia, ib, ic, id);
}

void Mesh::addBox(const Vector3& minimo, const Vector3& maximo,
                  float tileWidth, float tileHeight) {
    if (minimo.x >= maximo.x || minimo.y >= maximo.y || minimo.z >= maximo.z) {
        throw std::invalid_argument("Mesh: a caixa precisa ter tamanho positivo nos três eixos");
    }

    float x0 = minimo.x, y0 = minimo.y, z0 = minimo.z;
    float x1 = maximo.x, y1 = maximo.y, z1 = maximo.z;

    // Para cada face: olhando de fora, a = baixo-esquerda, b = baixo-direita,
    // c = cima-direita, d = cima-esquerda (sentido anti-horário).
    // A normal (b - a) x (d - a) aponta para fora da caixa.

    // Frente (z = z1, normal +z): a direita de quem olha é +x.
    addRectangle(Vector3(x0, y0, z1), Vector3(x1, y0, z1), Vector3(x1, y1, z1),
                 Vector3(x0, y1, z1), tileWidth, tileHeight);
    // Fundo (z = z0, normal -z): olhando de trás, a direita é -x.
    addRectangle(Vector3(x1, y0, z0), Vector3(x0, y0, z0), Vector3(x0, y1, z0),
                 Vector3(x1, y1, z0), tileWidth, tileHeight);
    // Lado direito (x = x1, normal +x): a direita é -z.
    addRectangle(Vector3(x1, y0, z1), Vector3(x1, y0, z0), Vector3(x1, y1, z0),
                 Vector3(x1, y1, z1), tileWidth, tileHeight);
    // Lado esquerdo (x = x0, normal -x): a direita é +z.
    addRectangle(Vector3(x0, y0, z0), Vector3(x0, y0, z1), Vector3(x0, y1, z1),
                 Vector3(x0, y1, z0), tileWidth, tileHeight);
    // Topo (y = y1, normal +y): visto de cima, a direita é +x e "para cima" é -z.
    addRectangle(Vector3(x0, y1, z1), Vector3(x1, y1, z1), Vector3(x1, y1, z0),
                 Vector3(x0, y1, z0), tileWidth, tileHeight);
    // Base (y = y0, normal -y): vista de baixo, a direita é +x e "para cima" é +z.
    addRectangle(Vector3(x0, y0, z0), Vector3(x1, y0, z0), Vector3(x1, y0, z1),
                 Vector3(x0, y0, z1), tileWidth, tileHeight);
}

bool Mesh::hitsBoundingBox(const Ray& ray, float tMin, float tMax) const {
    if (vertices_.empty()) {
        return false;
    }

    // Teste das "fatias" (slab test). Em cada eixo, a caixa é a fatia entre dois
    // planos, por exemplo x = xmin e x = xmax. O raio O + tD entra e sai dessa
    // fatia nos t em que O.x + t*D.x vale xmin e xmax:
    //     t1 = (xmin - O.x) / D.x      t2 = (xmax - O.x) / D.x
    // O raio está dentro da caixa quando está dentro das três fatias ao mesmo
    // tempo: o intervalo [tMin, tMax] vai sendo cortado por cada fatia e, se
    // ficar vazio, o raio passa longe da caixa e nenhum triângulo pode ser atingido.
    //
    // A folga evita perder caixas "achatadas" (um chão tem altura zero em y).
    float folga = 1e-3f;
    float origem[3] = {ray.origin.x, ray.origin.y, ray.origin.z};
    float direcao[3] = {ray.direction.x, ray.direction.y, ray.direction.z};
    float minimo[3] = {boxMin_.x - folga, boxMin_.y - folga, boxMin_.z - folga};
    float maximo[3] = {boxMax_.x + folga, boxMax_.y + folga, boxMax_.z + folga};

    for (int eixo = 0; eixo < 3; eixo++) {
        if (std::fabs(direcao[eixo]) < 1e-12f) {
            // Raio paralelo aos dois planos deste eixo: ele nunca entra nem sai
            // da fatia, então precisa já começar dentro dela.
            if (origem[eixo] < minimo[eixo] || origem[eixo] > maximo[eixo]) {
                return false;
            }
        } else {
            float t1 = (minimo[eixo] - origem[eixo]) / direcao[eixo];
            float t2 = (maximo[eixo] - origem[eixo]) / direcao[eixo];
            if (t1 > t2) {
                // Com a direção negativa, o raio passa primeiro pelo plano do máximo.
                float troca = t1;
                t1 = t2;
                t2 = troca;
            }
            if (t1 > tMin) tMin = t1;
            if (t2 < tMax) tMax = t2;
            if (tMin > tMax) {
                return false;
            }
        }
    }
    return true;
}

bool Mesh::intersect(const Ray& ray, float tMin, float tMax, HitRecord& hit) const {
    // Primeiro a caixa envolvente: se o raio nem passa por ela, não há por que
    // testar os triângulos um a um. Isso deixa a imagem bem mais rápida.
    if (!hitsBoundingBox(ray, tMin, tMax)) {
        return false;
    }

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

bool Mesh::bounds(Vector3& minimo, Vector3& maximo) const {
    if (vertices_.empty()) {
        return false;
    }
    minimo = boxMin_;
    maximo = boxMax_;
    return true;
}
