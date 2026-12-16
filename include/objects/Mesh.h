#pragma once

#include "core/Vector3.h"
#include "objects/Object.h"

#include <vector>

// Malha de triângulos.
// Primeiro adicionamos os vértices (cada um com a sua posição e as suas
// coordenadas de textura u e v) e depois os triângulos. Um triângulo só guarda
// os números (índices) dos seus três vértices, assim um mesmo vértice pode ser
// usado por vários triângulos.
//
// Ordem dos vértices: olhando a face pelo lado de fora do objeto, os três
// vértices devem estar no sentido anti-horário. É isso que define o lado de fora.
class Mesh : public Object {
public:
    struct Vertex {
        Vector3 position;
        float u;
        float v;
    };

    struct Triangle {
        int i1;
        int i2;
        int i3;
    };

    // Começa vazia. O material não é copiado: guardamos só o endereço.
    Mesh(const Material* material);

    // Devolve o índice do novo vértice (0 para o primeiro, 1 para o segundo...).
    // u e v são as coordenadas de textura desse vértice. Valores fora de [0, 1]
    // fazem a textura se repetir (por exemplo, u de 0 a 3 repete 3 vezes).
    int addVertex(const Vector3& position, float u, float v);

    // Dá erro (std::invalid_argument) se algum índice não existir, se houver
    // índice repetido ou se os três vértices estiverem numa mesma reta.
    void addTriangle(int i1, int i2, int i3);

    // Atalho para um quadrilátero (uma parede, por exemplo): vira os triângulos
    // (i1, i2, i3) e (i1, i3, i4). Os quatro vértices devem estar no mesmo plano,
    // em sentido anti-horário.
    void addQuad(int i1, int i2, int i3, int i4);

    // Retângulo (ou paralelogramo) com a textura já ajustada ao tamanho dele.
    // Olhando a face pelo lado de fora: a = canto de baixo à esquerda,
    // b = baixo à direita, c = cima à direita, d = cima à esquerda.
    // A textura se repete a cada tileWidth unidades na direção a -> b
    // e a cada tileHeight unidades na direção a -> d.
    // Exemplo: parede de 6 x 3 com tileWidth = tileHeight = 3 mostra a imagem 2 x 1 vezes.
    // Dá erro (std::invalid_argument) se tileWidth ou tileHeight não forem positivos.
    void addRectangle(const Vector3& a, const Vector3& b, const Vector3& c,
                      const Vector3& d, float tileWidth, float tileHeight);

    // Caixa alinhada aos eixos (paredes, portas, degraus...): as seis faces,
    // cada uma com addRectangle. Nas quatro faces de lado a textura fica "em pé"
    // (v sobe junto com o y do mundo).
    // Dá erro (std::invalid_argument) se o mínimo não for menor que o máximo
    // nos três eixos, ou se os tamanhos da textura não forem positivos.
    void addBox(const Vector3& minimo, const Vector3& maximo,
                float tileWidth, float tileHeight);

    bool intersect(const Ray& ray, float tMin, float tMax,
                   HitRecord& hit) const override;
    bool bounds(Vector3& minimo, Vector3& maximo) const override;

    int vertexCount() const { return (int)vertices_.size(); }
    int triangleCount() const { return (int)triangles_.size(); }
    const Material* material() const { return material_; }
    const std::vector<Vertex>& vertices() const { return vertices_; }
    const std::vector<Triangle>& triangles() const { return triangles_; }

private:
    // Testa um triângulo só. Se não acertar, não altera hit.
    bool intersectTriangle(const Ray& ray, const Triangle& tri, float tMin,
                           float tMax, HitRecord& hit) const;

    // O raio passa pela caixa envolvente (entre tMin e tMax)?
    bool hitsBoundingBox(const Ray& ray, float tMin, float tMax) const;

    std::vector<Vertex> vertices_;
    std::vector<Triangle> triangles_;
    const Material* material_;

    // Caixa envolvente: o menor e o maior x, y e z entre todos os vértices.
    // Atualizada a cada addVertex.
    Vector3 boxMin_;
    Vector3 boxMax_;
};
