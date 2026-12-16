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
│   ├── materials/  Material, Texture, ImageTexture, RepeatedTexture, MaterialCatalog
│   ├── transform/  Quaternion, TransformedObject
│   ├── lights/     Light, PointLight, SpotLight, DirectionalLight
│   ├── camera/     Camera, ViewPresets
│   ├── render/     Renderer, ViewState
│   ├── ui/         Display, Application, ControlPanel, EditPanel, PixelFont, ObserverController, Picker
│   └── scene/      Scene, EditableObject, CenarioIuri, CenarioArthur, CenarioCaio, DoorNumber, TexturePath
├── src/            mesma organização, com os .cpp
├── assets/
│   └── textures/   fotos em PPM (ver "Texturas" abaixo)
├── tools/          programas de teste (fora do executável)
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
- [x] 1.1 Coerência temática, sem objetos jogados ao acaso (obrigatório) - todos
- [x] 1.2 Todos os objetos no primeiro octante, com vértices de x, y e z positivos (obrigatório) - todos
- [x] 1.3.1 Pelo menos uma esfera, um cilindro, um cone e uma malha (obrigatório) - Iuri
- [x] 1.3.2 Pelo menos quatro materiais distintos (obrigatório) - Iuri
- [x] 1.3.3 Pelo menos uma textura aplicada (obrigatório) - Iuri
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
- [x] 3.1.2.1 Perspectiva com um ponto de fuga (+0,5) - Caio
- [x] 3.1.2.2 Perspectiva com dois pontos de fuga (+0,5) - Caio
- [x] 3.1.2.3 Perspectiva com três ou mais pontos de fuga (+0,5) - Caio
- [x] 3.2 Ortográfica (+0,5) - Caio
- [x] 3.3 Oblíqua (+0,5) - Caio

### 4. Sombra
- [x] Sombra (obrigatório) - Arthur

### 5. Interatividade
- [x] 5.1 Pick (obrigatório) - Iuri
- [x] 5.2 Interface gráfica (+0,5 a 1,0) - Caio

### 6. Imagem
- [x] Imagem gerada por ray casting com pelo menos 500 x 500 pixels (obrigatório) - todos

### 7. Criatividade
- [ ] Criatividade e beleza (até +1,0) - todos

### Além da lista
- [x] Movimento do observador: W A S D para andar, Q para subir e E para descer - Caio
- [x] Transformações básicas por objeto na interface (mover digitando coordenadas, girar por quatérnio, escalar e cisalhar) e giro da vista pelas setas - Caio
- [x] Interface: girar a vista com o botão direito, zoom pela roda do mouse, botões com destaque e dica, barra de status, tecla 0 (vista inicial) e tecla P (salvar imagem) - Caio
- [x] Painel de edição: mostra o pick, move (translação) e pinta o objeto selecionado com qualquer cor RGB; o espelho acompanha o original - Iuri
- [x] Páginas CÂMERA (Eye, At, Up, d e janela digitados) e LUZES (intensidade, posição, direção e abertura do spot de todas as luzes, sem clicar nelas); ponto fixo digitado para girar, escalar e cisalhar; aba ESPELHO (plano por um ponto e uma normal: espelhar o próprio objeto ou criar uma cópia espelhada); distância do olho até o ponto clicado - Iuri

## Divisão de tarefas

Cada tarefa de código recebeu um peso: 1 (fácil), 2 (média) ou 3 (difícil). Os três ficam com 15 pontos, uma casa e mais dois elementos no cenário. Os pesos são estimativa: se algo se mostrar bem mais difícil, a equipe redistribui.

| | Iuri | Arthur | Caio |
|---|---|---|---|
| Área | Objetos, textura e pick | Transformações, luz e sombra | Câmera, projeções e interface |
| Peso do código | 15 | 15 | 15 |
| Cenário | Casa da esquerda, barril e bola | Casa do fundo, chão e escada | Casa da direita, portão e árvore |

### Iuri
- [x] Esfera (1)
- [x] Plano (1)
- [x] Cilindro (2)
- [x] Cone (2)
- [x] Malha triangular (3), com caixa envolvente para acelerar
- [x] Textura e mapeamento UV (3)
- [x] Quatro materiais (1)
- [x] Pick (2)
- [x] Cenário: casa 23 (esquerda), muro amarelo, tanque, barril (escala) e bola

### Arthur
- [x] `Matrix4`: translação, escala e rotação em x, y e z (2)
- [x] Rotação em eixo arbitrário com quatérnios (3)
- [x] Cisalhamento (1)
- [x] Espelho em relação a um plano arbitrário (2)
- [x] Luzes pontual e ambiente (2)
- [x] Luz spot (2)
- [x] Luz direcional (1)
- [x] Sombras (2)
- [x] Cenário: casas 14 e 71 (fundo), chão, escada (corrimão por cisalhamento), bujões (translação), muro do fundo e luzes

### Caio
- [x] Câmera com Eye, At e Up (2)
- [x] Distância focal e janela (1)
- [x] Perspectiva com zoom in e zoom out (1)
- [x] Vistas com 1, 2 e 3 pontos de fuga (2)
- [x] Projeção ortográfica (1)
- [x] Projeção oblíqua (3)
- [x] Interface gráfica (3)

  > **Aviso para o Caio:** a biblioteca Dear ImGui talvez ajude bastante aqui, porque já traz botões e painéis prontos. Não sabemos se o professor permite, então confirme com ele antes e decida se quer usar.

- [x] Movimento do observador com W A S D, Q e E (2)
- [x] Cenário: casa 72 (direita, janela por espelho), portão (espelho), caixotes (rotação em y), vasos, balde (quatérnio), árvore e o muro desse lado

## Regras do cenário

- Todos os objetos ficam no primeiro octante (x, y e z positivos)
- O eixo y aponta para cima
- O pátio ocupa x de 1 a 31 e z de 1 a 31, com o chão em y = 1
- Casa 23 (esquerda, Iuri): x de 1 a 9, z de 1 a 10, sobrado com a porta no andar de cima
- Casas 14 e 71 (fundo, Arthur): x de 9 a 23, z de 1 a 9
- Casa 72 (direita, Caio): x de 23 a 31, z de 12 a 28
- Muro amarelo (Iuri): x = 6, de z = 10 a 24, e z = 24, de x = 1 a 6; forma o corredor da entrada, que termina no portão (x = 1)
- O centro é o pátio; atrás do muro amarelo (x de 1 a 6, z de 10 a 24) é "fora" da vila
- Transformações usadas na cena: translação (bujões), rotação em y (caixotes), quatérnio (balde caído), escala (barril), cisalhamento (corrimão) e espelho (portão e janela da casa 72)
- Cada parte do cenário fica no seu próprio arquivo

## Texturas

Fotos do [ambientCG](https://ambientcg.com) (licença CC0, uso livre), convertidas para PPM. Nas fotos de relevo (pedras, telhas, zinco, tábuas), a oclusão ambiente e o mapa de normais do próprio pacote foram "assados" na cor, porque o ray casting não usa mapa de normais.

| Arquivo | Foto | Onde |
|---|---|---|
| `pavingstones.ppm` | PavingStones054 (cor menos saturada) | chão |
| `claytiles.ppm` | RoofingTiles014A | telhado das casas 14 e 71 |
| `corrugated.ppm` | CorrugatedSteel005 | telhado da casa 72 |
| `corrugated_light.ppm` | CorrugatedSteel003 | telhado da casa 23 |
| `concrete.ppm` | Concrete031 | casa 72, tanque, escada |
| `lightplanks.ppm` | Planks021 | caixotes |
| `bricks.ppm`, `planks.ppm`, `plaster.ppm` | escolhidas pelo Iuri | tijolos, portas/portão/barril, reboco das casas |

O programa acha a pasta `assets/textures` rodando da raiz do projeto ou de dentro de `build/`.

## Como rodar

Precisa do CMake, de um compilador C++17 e do GLFW (no MinGW: `libglfw3.a` e `include/GLFW`). A partir da raiz do projeto:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/vila_do_chaves
```

Use **Release**: em Debug cada imagem demora vários segundos. No Windows com MinGW, acrescente `-G "MinGW Makefiles"` no primeiro comando e ponha `C:\mingw64\bin` no `PATH` (as DLLs do compilador ficam lá).

Também dá para gravar a imagem sem abrir a janela: `./build/vila_do_chaves render imagem.ppm [modo]`, com modo `perspectiva`, `ortografica`, `cavaleira`, `cabinet`, `1ponto`, `2pontos`, `3pontos` ou `topo`.

### A janela

À esquerda fica a imagem do ray casting (500 x 500), com a faixa de botões das projeções e do zoom em cima. À direita fica o painel de edição.

A janela abre no maior tamanho que cabe na tela (centralizada, com a mesma proporção) e pode ser redimensionada. A **resolução continua 500 x 500**: a cena é calculada com 500 x 500 raios e cada pixel só é mostrado maior (`glPixelZoom`). Os cliques são convertidos de volta para o pixel da imagem.

| Ação | Como |
|---|---|
| Andar / subir e descer | W A S D / Q e E |
| Girar a vista (sem sair do lugar) | setas do teclado (esquerda e direita viram, cima e baixo olham) ou botão direito do mouse apertado + arrastar |
| Projeção | teclas 1 a 8 ou os botões de cima (passe o mouse sobre um botão e a barra de baixo explica o que ele faz) |
| Zoom | + e -, roda do mouse ou os botões de cima |
| Vista inicial | tecla 0 (perspectiva, câmera geral do pátio, zoom 1x) |
| Salvar a imagem | tecla P: grava a cena em qualidade total em `captura_001.ppm`, `captura_002.ppm`, ... na pasta onde o programa foi aberto |
| Páginas do painel | OBJETO, CÂMERA, LUZES e AJUDA (os botões do alto do painel). CÂMERA e LUZES funcionam sem nada selecionado |
| Selecionar (pick) | clique no objeto: ele ganha um contorno amarelo e o painel mostra nome, ponto, normal, distância (o `t` do raio e a distância de agora do olho até o ponto, `\|P - Eye\|`), deslocamento e cor |
| Objeto inteiro ou só a peça | botões INTEIRO / SÓ ESTA PEÇA (peças com o mesmo começo de nome, antes do `:` ou do ` (`, formam um objeto) |
| Abas do objeto | MOVER, GIRAR, ESCALA, CISALHAR, ESPELHO e COR: cada uma tem as transformações de um tipo, aplicadas ao objeto selecionado (inteiro ou só a peça) |
| Mover (translação) | aba MOVER: botões X- X+ Y- Y+ Z- Z+ (passo 0,1, 0,5 ou 1), Shift + setas (x e z) e Page Up / Page Down (y); ou **digitar a posição do centro do objeto** nos campos X, Y, Z e apertar Enter (ou IR PARA A POSIÇÃO) |
| Girar (quatérnio) | aba GIRAR: digite o eixo (x, y, z) e os graus e aperte Enter (ou GIRAR); o painel mostra o quatérnio `q = (eixo · sen(a/2), cos(a/2))`. Os botões X- X+ Y- Y+ Z- Z+ giram pelos graus digitados em torno de cada eixo. O objeto gira em torno do **ponto fixo** digitado em "EM TORNO DO PONTO" (vazio = o centro do objeto; botões CENTRO e PONTO CLICADO): `P' = C + q (P - C) q*` |
| Escalar | aba ESCALA: fatores em x, y e z (Enter ou APLICAR ESCALA), ou os atalhos -10%, +10%, X2 e X0.5 (escala uniforme). Também tem o ponto fixo (vazio = o centro). Vale para qualquer objeto, inclusive esfera e cone (vira elipsoide, cone torto...), porque quem é transformado é o raio |
| Cisalhar | aba CISALHAR: seis fatores (XY, XZ, YX, YZ, ZX, ZY); por exemplo XY = 0,5 faz x ganhar 0,5 · y, inclinando o objeto. Convenção: a **primeira letra é a coordenada que muda** e a **segunda é a coordenada de que ela depende** (`x' = x + XY·y + XZ·z`, `y' = y + YX·x + YZ·z`, `z' = z + ZX·x + ZY·y`; o XY fica na linha x, coluna y da matriz). Também tem o ponto fixo. Fatores que deixam a matriz sem inversa são recusados |
| Espelhar | aba ESPELHO: digite um ponto `P0` do plano (vazio = o centro do objeto) e a normal `N` (ou PLANO NO PONTO CLICADO, que usa o ponto e a normal do pick). ESPELHAR O PRÓPRIO OBJETO leva o objeto para o outro lado do plano (`P' = P - 2((P - P0)·N)N`, com `N` unitária); CRIAR CÓPIA ESPELHADA cria um objeto novo ("Cópia espelhada 1: ...") que segue o original (se ele anda, a cópia anda refletida) e pode ser editado como os outros. O RESET apaga as cópias |
| Câmera | página CÂMERA: os campos mostram a câmera atual; digite **Eye**, **At**, **Up** (um vetor, não um ponto), **d** (distância focal) e a **janela** (xmin, xmax, ymin, ymax) e aperte Enter (ou APLICAR CÂMERA). O painel mostra a base `u, v, w`. Up paralelo a Eye - At, Eye = At, d <= 0 ou janela invertida são recusados |
| Luzes | página LUZES: um botão por luz, com o que ela é no cenário: AMB (ambiente), SOL (direcional), PÁTIO (pontual: lâmpada invisível no alto do pátio, y = 11), LUMIN. (spot: a luminária de cone nas casas 14 e 71) e POSTE (pontual: a lâmpada do poste, ao lado da casa 72). Nessa página, cada luz com posição aparece na cena com um círculo e o nome (amarelo = a escolhida; o spot ganha um traço para onde aponta), usando `Camera::projectPoint`, o caminho contrário do `generateRay`. Para cada uma: intensidade R, G, B (0 apaga), posição (pontual e spot), direção (direcional: do ponto até a luz; spot: para onde aponta) e, no spot, o ângulo interno e o externo em graus (luz cheia dentro do interno, enfraquecendo até o externo). Mexer na posição ou na direção move as sombras. LUZES ORIGINAIS (ou o RESET) volta ao começo |
| Digitar num campo | clique no campo; dígitos, `.` (ou `,`) e `-` entram, Backspace apaga, Tab vai ao próximo campo, Enter aplica e Esc cancela (nesse momento as teclas de comando e W A S D ficam desligadas) |
| Voltar ao lugar | botão VOLTAR AO LUGAR (desfaz posição, giro, escala e cisalhamento) |
| Tela cheia | tecla F ou F11 (de novo para voltar): a imagem cresce sem esticar, com faixas pretas nas sobras, e o mouse continua acertando os botões e o pick |
| Resetar a cena | botão RESET (último da faixa de cima) ou tecla R: todas as peças voltam ao lugar, sem giro, escala nem cisalhamento, e com a cor original; as cópias espelhadas somem e as luzes voltam ao começo; a câmera e a seleção ficam |
| Cor | barras R, G e B (0 a 255): clique ou arraste; a cor vale na hora. Os quadradinhos são atalhos; COR ORIGINAL volta ao material. Ao selecionar, as barras começam com a cor do objeto no ponto clicado |
| Fechar | Esc |

As transformações se acumulam e valem para o objeto inteiro (todas as peças giram, escalam ou cisalham em torno do centro do conjunto). O giro, a escala e o cisalhamento são aplicados no raio, não nos vértices: o raio volta ao espaço do objeto pela matriz inversa e a normal usa a inversa transposta, a mesma ideia do `TransformedObject`. Um espelho (os do Caio) continua seguindo só a translação do original; já a cópia espelhada criada pela interface segue tudo (posição, giro, escala, cisalhamento e cor), porque ela é o próprio original visto através da matriz de reflexão (um `TransformedObject` em volta do `EditableObject` do original).

A barra escura no pé da cena mostra o modo, o zoom e a posição do olho; ela também avisa quando a imagem foi salva ou a vista voltou ao início.

Espelho: a janela da direita da casa 72 e a folha da direita do portão são espelhos. Movendo **só a peça original**, o espelho anda refletido (o deslocamento `d` vira `d - 2(d·n)n`: no plano z = constante, só o z troca de sinal). Movendo o **objeto inteiro**, o plano do espelho anda junto e o espelho acompanha o resto.

## Testes

Programas em `tools/`, compilados sem a janela (sem `Display.cpp` nem `main.cpp`), a partir da raiz:

```
g++ -std=c++17 -O2 -pthread -Iinclude tools/cenario_test.cpp $(ls src/*/*.cpp | grep -v ui/Display.cpp | grep -v main.cpp) -o cenario_test
./cenario_test
```

`cenario_test` confere os requisitos do cenário (primeiro octante, tipos de objeto, materiais, textura, transformações e luzes); `app_test` confere as transformações por objeto (caixa envolvente, giro, escala, cisalhamento, campos de texto) e a interface (girar a vista, roda do mouse, vista inicial, salvar imagem, destaque dos botões), o movimento, o pick, a edição (mover, pintar, espelho) e as páginas novas (câmera digitada, luzes, ponto fixo, espelhar e cópia espelhada, distância ao olho); `projection_test` confere as projeções. `zoom_test` compila só com `src/camera/Camera.cpp`.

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
