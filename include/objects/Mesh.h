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

    bool intersect(const Ray& ray, float tMin, float tMax,
                   HitRecord& hit) const override;

    int vertexCount() const { return (int)vertices_.size(); }
    int triangleCount() const { return (int)triangles_.size(); }
    const Material* material() const { return material_; }
    const std::vector<Vertex>& vertices() const { return vertices_; }
    const std::vector<Triangle>& triangles() const { return triangles_; }

private:
    // Testa um triângulo só. Se não acertar, não altera hit.
    bool intersectTriangle(const Ray& ray, const Triangle& tri, float tMin,
                           float tMax, HitRecord& hit) const;

    std::vector<Vertex> vertices_;
    std::vector<Triangle> triangles_;
    const Material* material_;
};
