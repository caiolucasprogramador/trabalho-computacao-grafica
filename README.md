# Vila do Chaves em Ray Casting

Projeto final de Computação Gráfica (UFC). A ideia é montar o pátio da vila e renderizar tudo com um motor de ray casting escrito por nós em C++, orientado a objetos.

**Equipe:** Iuri, Arthur e Caio

> Status: em desenvolvimento. Este README descreve a organização do projeto e o andamento das tarefas.

## Tecnologias

- C++17
- CMake
- GLFW e OpenGL, só para abrir a janela e mostrar os pixels

Todo o cálculo da imagem é feito no nosso código, na CPU.

## Estrutura de pastas

```
.
├── CMakeLists.txt
├── include/
│   ├── core/       Vector3, Matrix4, Ray, HitRecord, Color
│   ├── objects/    Object, Sphere, Plane, Cylinder, Cone, Mesh
│   ├── materials/  Material, Texture
│   ├── transform/  Quaternion, TransformedObject
│   ├── lights/     Light, PointLight, SpotLight, DirectionalLight
│   ├── camera/     Camera, Projection
│   ├── render/     Renderer, Framebuffer
│   ├── ui/         Display, Picker, Gui
│   └── scene/      Scene, CenarioIuri, CenarioArthur, CenarioCaio
├── src/            mesma organização, com os .cpp
├── assets/
│   ├── textures/
│   └── models/
└── docs/
```

## Contratos em comum

Antes de cada um ir para o seu lado, os três escrevem juntos estas interfaces. Depois disso, qualquer mudança nelas precisa ser combinada com a equipe.

```cpp
class Object {
public:
    virtual ~Object() = default;
    virtual bool intersect(const Ray& ray, float tMin, float tMax,
                           HitRecord& hit) const = 0;
};

struct LightSample {
    Vector3 direction;  // do ponto até a luz
    float   distance;   // usada no raio de sombra
    Color   intensity;
};

class Light {
public:
    virtual ~Light() = default;
    virtual LightSample sample(const Vector3& point) const = 0;
};

class Camera {
public:
    Ray generateRay(int px, int py, int width, int height) const;
};
```

O `HitRecord` guarda: distância `t`, ponto, normal, coordenadas de textura `u` e `v`, material e o objeto atingido.

## Requisitos e pontuações da apresentação final

Os itens com pontos são bônus, e vamos fazer todos. O nome no fim é de quem cuida.

### 1. Cenário
- [ ] 1.1 Coerência temática, sem objetos jogados ao acaso (obrigatório) - todos
- [ ] 1.2 Todos os objetos no primeiro octante, com vértices de x, y e z positivos (obrigatório) - todos
- [ ] 1.3.1 Pelo menos uma esfera, um cilindro, um cone e uma malha (obrigatório) - Iuri
- [ ] 1.3.2 Pelo menos quatro materiais distintos (obrigatório) - Iuri
- [ ] 1.3.3 Pelo menos uma textura aplicada (obrigatório) - Iuri
- [x] 1.4.1 Translação (obrigatório) - Arthur
- [x] 1.4.2 Rotação em torno de x, y ou z (obrigatório) - Arthur
- [x] 1.4.2 Rotação em eixo arbitrário, por mudança de sistema de coordenadas ou quatérnios (obrigatório um dos dois, vamos de quatérnios) - Arthur
- [x] 1.4.3 Escala (obrigatório) - Arthur
- [x] 1.4.4 Cisalhamento (+0,5) - Arthur
- [x] 1.4.5 Espelho em relação a um plano arbitrário (+0,5) - Arthur
- [x] 1.5.1 Luz pontual (obrigatório) - Arthur
- [x] 1.5.2 Luz spot (+1,0) - Arthur
- [x] 1.5.3 Luz direcional (+0,5) - Arthur
- [x] 1.5.4 Luz ambiente (obrigatório) - Arthur

### 2. Câmera
- [x] 2.1 Especificar posição (Eye), ponto de visada (At) e orientação (Up) (obrigatório) - Caio
- [x] 2.2.1 Distância focal, d (obrigatório) - Caio
- [x] 2.2.2 Campo de visão pela janela: xmin, xmax, ymin, ymax (obrigatório) - Caio

### 3. Projeções
- [x] 3.1 Perspectiva (obrigatório) - Caio
- [x] 3.1.1 Zoom out e zoom in alterando os parâmetros da câmera (obrigatório) - Caio
- [ ] 3.1.2.1 Perspectiva com um ponto de fuga (+0,5) - Caio
- [ ] 3.1.2.2 Perspectiva com dois pontos de fuga (+0,5) - Caio
- [ ] 3.1.2.3 Perspectiva com três ou mais pontos de fuga (+0,5) - Caio
- [ ] 3.2 Ortográfica (+0,5) - Caio
- [ ] 3.3 Oblíqua (+0,5) - Caio

### 4. Sombra
- [x] Sombra (obrigatório) - Arthur

### 5. Interatividade
- [ ] 5.1 Pick (obrigatório) - Iuri
- [ ] 5.2 Interface gráfica (+0,5 a 1,0) - Caio

### 6. Imagem
- [ ] Imagem gerada por ray casting com pelo menos 500 x 500 pixels (obrigatório) - todos

### 7. Criatividade
- [ ] Criatividade e beleza (até +1,0) - todos

### Além da lista
- [ ] Movimento do observador: W A S D para andar, Q para subir e E para descer - Caio

## Divisão de tarefas

Cada tarefa de código recebeu um peso: 1 (fácil), 2 (média) ou 3 (difícil). Os três ficam com 15 pontos, uma casa e mais dois elementos no cenário. Os pesos são estimativa: se algo se mostrar bem mais difícil, a equipe redistribui.

| | Iuri | Arthur | Caio |
|---|---|---|---|
| Área | Objetos, textura e pick | Transformações, luz e sombra | Câmera, projeções e interface |
| Peso do código | 15 | 15 | 15 |
| Cenário | Casa da esquerda, barril e bola | Casa do fundo, chão e escada | Casa da direita, portão e árvore |

### Iuri
- [ ] Esfera (1)
- [ ] Plano (1)
- [ ] Cilindro (2)
- [ ] Cone (2)
- [ ] Malha triangular (3)
- [ ] Textura e mapeamento UV (3)
- [ ] Quatro materiais (1)
- [ ] Pick (2)
- [ ] Cenário: casa da esquerda, barril, bola e o muro desse lado

### Arthur
- [x] `Matrix4`: translação, escala e rotação em x, y e z (2)
- [x] Rotação em eixo arbitrário com quatérnios (3)
- [x] Cisalhamento (1)
- [x] Espelho em relação a um plano arbitrário (2)
- [x] Luzes pontual e ambiente (2)
- [x] Luz spot (2)
- [x] Luz direcional (1)
- [x] Sombras (2)
- [x] Cenário: casa do fundo, chão, escada e o muro do fundo

### Caio
- [x] Câmera com Eye, At e Up (2)
- [x] Distância focal e janela (1)
- [x] Perspectiva com zoom in e zoom out (1)
- [ ] Vistas com 1, 2 e 3 pontos de fuga (2)
- [ ] Projeção ortográfica (1)
- [ ] Projeção oblíqua (3)
- [ ] Interface gráfica (3)

  > **Aviso para o Caio:** a biblioteca Dear ImGui talvez ajude bastante aqui, porque já traz botões e painéis prontos. Não sabemos se o professor permite, então confirme com ele antes e decida se quer usar.

- [ ] Movimento do observador com W A S D, Q e E (2)
- [ ] Cenário: casa da direita, portão, árvore e o muro desse lado

## Regras do cenário

- Todos os objetos ficam no primeiro octante (x, y e z positivos)
- O eixo y aponta para cima
- O pátio ocupa x de 1 a 31 e z de 1 a 31, com o chão em y = 1
- Casa da esquerda: x de 1 a 9. Casa do fundo: z de 1 a 9, com x de 10 a 22. Casa da direita: x de 23 a 31
- O centro é o pátio
- Cada parte do cenário fica no seu próprio arquivo

## Etapas

1. Os três: estrutura do projeto, `core/`, interfaces e uma caixa simples para montar as casas
2. Cada um: sua área, testando com uma esfera, uma luz e uma câmera simples
3. Integração das áreas
4. Montagem do cenário
5. Ajustes, imagem final (mínimo 500 x 500) e ensaio da apresentação

## Como trabalhamos

- Uma branch por área: `objetos`, `transformacoes` e `camera`
- Nada vai direto para a `main`: abrir pull request e pedir a revisão de um colega
- Integrar pelo menos uma vez por semana
- A `main` precisa sempre compilar
