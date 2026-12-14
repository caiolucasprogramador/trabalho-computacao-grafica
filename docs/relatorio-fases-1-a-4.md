# Relatório: fases 1 a 4 (parte do Caio)

Data: 13/12/2026. Nada foi commitado nem enviado. Tudo está na árvore de trabalho da `main` local.

## Resumo

| Fase | Entrega | Estado |
|---|---|---|
| 1 | Projeção oblíqua (cavaleira e cabinet) e vistas com 1, 2 e 3 pontos de fuga | Pronta e testada |
| 2 | `Scene`, `Renderer` com threads, `ViewState` e o comando `render` sem janela | Pronta e testada |
| 4 | `CenarioCaio`: casa da direita, muro, portão, árvore e poste de luz | Pronta e testada |
| 3 | Janela mostrando a imagem, W A S D Q E, painel de botões, zoom e pick | Código pronto e testado **sem janela**; **janela real não testada** |

Antes das fases, foi fechada a ortográfica (3.2), que já tinha mensagem de commit entregue.

O projeto passou a **gerar imagem**: a vila inteira (casa do Arthur, chão, escada, muro e o cenário do Caio) renderiza em 0,41 s em 500×500 e 1,6 s em 1000×1000, em 16 threads.

## O que foi feito, por fase

### Fase 1: câmera
- **Oblíqua (3.3).** `Projection::Oblique` com `setOblique(ângulo, escala)`, `setCavalier` (escala 1) e `setCabinet` (escala 0,5). O plano que passa por **At** é o de referência: o que está nele não é deformado nem deslocado, e a profundidade aparece inclinada. A primeira versão usava o plano do Eye e jogava a cena para fora da imagem (o deslocamento crescia com a distância da câmera). Foi corrigida e coberta por teste.
- **Pontos de fuga (3.1.2).** `ViewPresets::onePoint/twoPoint/threePoint`. Não são projeções novas, e sim a posição da câmera em relação aos eixos: de frente (1 ponto), na diagonal e na altura do alvo (2 pontos), na diagonal e de cima (3 pontos).
- **`Camera::translate`** (move Eye e At juntos, usado no WASD) e **validação de largura e altura** em `generateRay` (bug da revisão: `width = 0` devolvia `inf/NaN`).
- **Arquivos:** [Camera.h](../include/camera/Camera.h), [Camera.cpp](../src/camera/Camera.cpp), [ViewPresets.h](../include/camera/ViewPresets.h), [ViewPresets.cpp](../src/camera/ViewPresets.cpp), [projection_test.cpp](../tools/projection_test.cpp).

### Fase 2: renderizador
- **`Scene`:** junta o `CenarioArthur` e o `CenarioCaio` (por valor, com ponteiros, porque o cenário do Arthur não permite tirar a posse dos objetos). Reúne objetos, luzes e nomes para o pick. Tem um ponto de extensão documentado para o `CenarioIuri`.
- **`Renderer`:** um raio por pixel, objeto mais próximo, cor por `Lighting::shade`. Threads com distribuição dinâmica de faixas. `step > 1` renderiza em baixa resolução para o movimento. `Image::savePpm`.
- **`ViewState`:** câmera, modo e zoom sem depender de janela. Nas projeções paralelas a janela é calculada para mostrar a mesma área que a perspectiva mostraria em At. Oito modos: perspectiva, ortográfica, cavaleira, cabinet, 1, 2 e 3 pontos e planta.
- **`main.cpp`:** `render <saida.ppm> [modo] [tamanho]` grava a imagem sem abrir janela.
- **Arquivos:** [Scene.h](../include/scene/Scene.h), [Scene.cpp](../src/scene/Scene.cpp), [Renderer.h](../include/render/Renderer.h), [Renderer.cpp](../src/render/Renderer.cpp), [ViewState.h](../include/render/ViewState.h), [ViewState.cpp](../src/render/ViewState.cpp), [main.cpp](../src/main.cpp).

### Fase 4: `CenarioCaio`
- **Casa da direita** (x de 23,2 a 31, z de 11 a 21): paredes, telhado de duas águas, porta e duas janelas. De frente para o pátio.
- **Muro** (x de 30 a 31): três trechos de tijolo com textura xadrez repetida por tamanho, mais a abertura do portão.
- **Portão:** dois pilares com ponta de cone, sete barras (cilindros) e duas travessas.
- **Árvore:** tronco (cilindro) e duas copas (esferas).
- **Poste de luz:** uma luz pontual em (26, 9, 26). Foi preciso, porque as luzes do Arthur foram posicionadas para a casa do fundo e deixavam a casa da direita quase no escuro.
- Cobre os quatro tipos de objeto (malha, esfera, cilindro, cone) e sete materiais distintos. Textura: xadrez nos tijolos.
- **Arquivos:** [CenarioCaio.h](../include/scene/CenarioCaio.h), [CenarioCaio.cpp](../src/scene/CenarioCaio.cpp), [cenario_caio_test.cpp](../tools/cenario_caio_test.cpp).

### Fase 3: interatividade
- **`ObserverController`:** W/S andam no plano do chão na direção da visada, A/D para os lados, Q sobe e E desce. Velocidade constante na diagonal, altura mínima do olho 1,5, funciona também na vista de cima.
- **`ControlPanel` (5.2):** faixa de 10 botões desenhada na própria imagem, com fonte 3×5 embutida e sem dependências. O botão do modo ativo fica destacado.
- **`Application`:** liga cena, câmera, renderizador, painel, movimento e pick. Imagem grosseira (blocos de 3×3) enquanto anda e imagem completa ao parar. Tecla 1 a 8 troca o modo, + e - fazem zoom, clique escolhe botão ou faz pick.
- **`Display`:** passou a desenhar a imagem com `glDrawPixels` e a ler teclas e mouse por polling. Depende só da interface `DisplayListener`.
- **Arquivos:** [ObserverController](../include/ui/ObserverController.h), [ControlPanel](../include/ui/ControlPanel.h), [Application](../include/ui/Application.h), [DisplayListener.h](../include/ui/DisplayListener.h), [Display.h](../include/ui/Display.h), [Display.cpp](../src/ui/Display.cpp), [app_test.cpp](../tools/app_test.cpp).

## Verificação

| Conferência | Resultado |
|---|---|
| `projection_test`: oblíqua cabinet desloca (1,414; 1,414) a profundidade 4; cavaleira (2,828; 2,828); face frontal continua quadrada; ponto no plano de At não se move; ortográfica mantém a posição em qualquer profundidade; 1, 2 e 3 eixos convergem nas vistas de 1, 2 e 3 pontos; largura 0 lança exceção | **17 de 17 passaram** |
| `cenario_caio_test`: primeiro octante, nada abaixo do chão, dentro do pátio, tudo em x >= 23, os quatro tipos de objeto, 7 materiais | **7 de 7 passaram** |
| `app_test`: 13 conferências de movimento, 6 do painel, 15 da aplicação (modos, zoom, cliques, pick por região da planta, andar e parar) | **todas passaram** |
| `zoom_test` (existente) | compila e roda |
| Compilação com `-Wall -Wextra -Wpedantic`, todos os arquivos de `src/` | **sem avisos** |
| Desempenho: 500×500 em 0,41 s; 1000×1000 em 1,6 s | meta (< 1 s) atingida |
| Imagens dos oito modos, vistas de perto da casa e do portão, cena completa | conferidas visualmente |

O pick foi conferido pelas coordenadas: na planta, (27, 16) devolve a casa da direita, (26, 5) a árvore e (16, 5) a casa do Arthur.

## O que NÃO foi testado

- **A janela real.** GLFW e CMake não estão instalados nesta máquina. O `Display.cpp` foi compilado contra um cabeçalho falso, o que só confirma a sintaxe e as assinaturas. Não foi verificado: o desenho com `glDrawPixels`, as teclas e o mouse reais, a escala em telas HiDPI, nem o `cmake --build`.
- Por isso **não marquei no README** a interface gráfica (5.2) e o movimento do observador. Marque depois de rodar a janela.
- O renderizador não usa o cenário do Blender (`cenario.obj`); só os cenários em código.

Para testar a janela:
```bash
sudo apt install cmake libglfw3-dev
cmake -B build && cmake --build build
./build/vila_do_chaves
```

## Arquivos de outros integrantes alterados
- [Display.h](../include/ui/Display.h) e [Display.cpp](../src/ui/Display.cpp) (Arthur): `run()` passou a receber um `DisplayListener` e a desenhar a imagem. O construtor não mudou.
- [main.cpp](../src/main.cpp): ganhou o comando `render` e abre a `Application`. O comando `obj` foi mantido.
- O `Picker` (Iuri) e o `CenarioArthur` **não foram alterados**.

## Marcações no README
Marcados: 3.1.2.1, 3.1.2.2, 3.1.2.3, 3.2, 3.3 e as tarefas correspondentes, e o cenário do Caio. **Não marcados** por falta de teste na janela: 5.2, interface gráfica e movimento do observador.

## Imagens geradas (pasta de rascunho)
- Todos os modos: `/tmp/claude-1000/s/007914858856/scratchpad/final/todos_os_modos.png`
- Projeções com cubos: `/tmp/claude-1000/s/007914858856/scratchpad/fase1/vistas.png`
- Painel na janela: `/tmp/claude-1000/s/007914858856/scratchpad/fase3/app_all.png`
- Casa, portão e árvore de perto: `/tmp/claude-1000/s/007914858856/scratchpad/fase2/all2.png`

Esta pasta é apagada ao reiniciar o computador. As imagens finais em 500×500 podem ser regeneradas com `./vila_do_chaves render saida.ppm <modo>`.

## Pendências
1. **Rodar a janela** (acima) e, funcionando, marcar 5.2 e o movimento.
2. **Casa da esquerda, barril e bola** (Iuri). Sem isso, a faixa x de 1 a 9 fica vazia. O `Scene` já tem onde encaixar o cenário dele.
3. **Materiais e transformações na cena do Arthur.** O código existe, mas o cenário só usa caixas com materiais simples e nenhum `TransformedObject`. Os itens 1.4 do README precisam aparecer na imagem.
4. **Pick (5.1)** está ligado e testado no código, mas depende da janela real para o clique.
5. **Push e pull requests.** A `main` local está bem à frente da remota. O README exige PR e revisão de um colega.
6. **Itens da revisão que continuam abertos:** normais viradas para fora em uns objetos e para o raio em outros, `TransformedObject` com referência solta, `Mesh` sem estrutura de aceleração (hoje não é problema: 0,4 s), `MaterialCatalog` sem uso.
7. **ImGui:** não foi usado. Perguntar ao professor se é permitido; o painel próprio funciona sem ele.

## Mensagens de commit sugeridas (uma por fase)
Os arquivos de cada fase estão listados nas seções acima. A ortográfica já tem a mensagem entregue antes.

```
feat: adiciona projeção oblíqua e vistas com 1, 2 e 3 pontos de fuga

- Projection::Oblique (cavaleira e cabinet), com plano de referência em At
- ViewPresets com as vistas de 1, 2 e 3 pontos de fuga
- Camera::translate e validação de largura e altura em generateRay
- tools/projection_test.cpp com conferências numéricas e imagens
```
```
feat: adiciona Scene, Renderer com threads e o comando render

- Scene junta os cenários; Renderer faz o ray casting em várias threads
- ViewState guarda câmera, modo de projeção e zoom
- ./vila_do_chaves render <saida.ppm> [modo] gera a imagem sem janela
```
```
feat: adiciona o cenário do Caio com casa da direita, portão, árvore e muro

- casa com telhado, porta e janelas; muro de tijolos; portão com barras e pilares
- árvore com tronco cilíndrico e copas esféricas; poste de luz
- tools/cenario_caio_test.cpp confere as regras do README
```
```
feat: liga a janela ao renderizador com WASD/QE, painel de botões e pick

- Application, ObserverController e ControlPanel (testáveis sem janela)
- Display desenha a imagem e lê teclas e mouse
- tools/app_test.cpp
```
