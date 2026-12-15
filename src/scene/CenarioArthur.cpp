#include "scene/CenarioArthur.h"

#include "lights/AmbientLight.h"
#include "lights/DirectionalLight.h"
#include "lights/PointLight.h"
#include "lights/SpotLight.h"
#include "materials/ImageTexture.h"
#include "materials/MaterialCatalog.h"
#include "objects/Cone.h"
#include "objects/Cylinder.h"
#include "objects/Mesh.h"
#include "objects/Sphere.h"
#include "scene/DoorNumber.h"
#include "scene/ObjImporter.h"
#include "scene/TexturePath.h"
#include "transform/Matrix4.h"
#include "transform/TransformedObject.h"

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

// Medidas (em unidades do mundo, ~1 metro):
//   Pátio:    x e z de 1 a 31, chão em y = 1.
//   Casa 14:  x de 9 a 16,5, z de 1 a 9 (frente em z = 9), laranja com barra vinho.
//   Casa 71:  x de 16,5 a 23, z de 1 a 8,4, amarela.
//   Telhado:  uma água só, de y = 6,6 no fundo (z = 1) a 5,4 na frente (z = 10,2).
//   Escada:   encostada no muro amarelo do Iuri (x de 6,3 a 8,3), sobe da frente
//             (z = 19) para o fundo até o patamar (z de 10 a 12, y = 5), na frente
//             da porta da casa 23.

namespace {
// Lado do pátio (x e z de 1 a 31).
const float kPatioSize = 30.0f;

void addLightsForBounds(std::vector<std::unique_ptr<Light>>& lights,
                        const Vector3& minimum, const Vector3& maximum) {
    const Vector3 size = maximum - minimum;
    const Vector3 center = (minimum + maximum) * 0.5f;
    const float height = std::max(size.y, 1.0f);
    const Vector3 lightPosition(center.x, maximum.y + height, center.z);

    lights.push_back(std::make_unique<AmbientLight>(Color(0.18f, 0.18f, 0.18f)));
    lights.push_back(std::make_unique<PointLight>(
        lightPosition, Color(0.75f, 0.70f, 0.62f)));
    lights.push_back(std::make_unique<SpotLight>(
        lightPosition, Vector3(0.0f, -1.0f, 0.0f),
        0.30f, 0.55f, Color(0.65f, 0.72f, 1.0f)));
    lights.push_back(std::make_unique<DirectionalLight>(
        Vector3(1.0f, 2.0f, 1.0f), Color(0.25f, 0.28f, 0.32f)));
}

// Moldura de janela (com uma cruz de madeira) na frente de uma parede virada
// para +z. (x0, y0) e (x1, y1) são os cantos da moldura; z é a face da parede.
void addWindowFrame(Mesh& mesh, float x0, float y0, float x1, float y1, float z) {
    const float xMeio = (x0 + x1) * 0.5f;
    const float yMeio = (y0 + y1) * 0.5f;
    mesh.addBox(Vector3(x0, y0, z), Vector3(x1, y1, z + 0.1f), x1 - x0, y1 - y0);
    mesh.addBox(Vector3(xMeio - 0.03f, y0 + 0.15f, z + 0.12f),
                Vector3(xMeio + 0.03f, y1 - 0.15f, z + 0.15f), 1.0f, 1.0f);
    mesh.addBox(Vector3(x0 + 0.15f, yMeio - 0.03f, z + 0.12f),
                Vector3(x1 - 0.15f, yMeio + 0.03f, z + 0.15f), 1.0f, 1.0f);
}
}  // namespace

void CenarioArthur::add(std::unique_ptr<Object> object, const std::string& name) {
    objects_.push_back(std::move(object));
    names_.push_back(name);
}

CenarioArthur::CenarioArthur() {
    // ---------------------------------------------------------------- texturas
    auto loadTexture = [this](const std::string& file) {
        textures_.push_back(std::make_unique<ImageTexture>(texturePath(file)));
        return textures_.back().get();
    };
    const Texture* pedras = loadTexture("pavingstones.ppm");
    const Texture* reboco = loadTexture("plaster.ppm");
    const Texture* tabuas = loadTexture("planks.ppm");
    const Texture* telhas = loadTexture("claytiles.ppm");
    const Texture* concreto = loadTexture("concrete.ppm");
    const Texture* tijolos = loadTexture("bricks.ppm");

    // ---------------------------------------------------------------- materiais
    // Os quatro tipos do catálogo (fosco, madeira, plástico e metal), com ka = kd.
    auto keep = [this](const Material& material) {
        materials_.push_back(std::make_unique<Material>(material));
        return materials_.back().get();
    };
    const Material* chao = keep(matteMaterial(Color(1.1f, 1.1f, 1.15f), pedras));
    const Material* laranja = keep(matteMaterial(Color(1.0f, 0.62f, 0.28f), reboco));
    const Material* vinho = keep(matteMaterial(Color(0.60f, 0.15f, 0.13f), reboco));
    const Material* amarelo = keep(matteMaterial(Color(1.0f, 0.84f, 0.32f), reboco));
    const Material* madeira = keep(woodMaterial(Color(1.0f, 1.0f, 1.0f), tabuas));
    const Material* vidro = keep(plasticMaterial(Color(0.25f, 0.35f, 0.42f), nullptr));
    const Material* telha = keep(woodMaterial(Color(1.05f, 1.0f, 1.0f), telhas));
    const Material* escada = keep(matteMaterial(Color(0.45f, 0.45f, 0.48f), concreto));
    const Material* corrimao = keep(woodMaterial(Color(0.70f, 0.45f, 0.26f), nullptr));
    const Material* tijolo = keep(matteMaterial(Color(1.0f, 1.0f, 1.0f), tijolos));
    const Material* bujao = keep(plasticMaterial(Color(0.78f, 0.80f, 0.82f), nullptr));
    const Material* ferro = keep(metalMaterial(Color(0.70f, 0.72f, 0.75f), nullptr));
    const Material* luminaria = keep(metalMaterial(Color(0.30f, 0.55f, 0.40f), nullptr));
    const Material* tinta = keep(matteMaterial(Color(0.95f, 0.95f, 0.90f), nullptr));

    // ---------------------------------------------------------------- chão
    // Em L: o pátio (x de 6 a 31) e o corredor de entrada (x de 1 a 6, na frente
    // do muro amarelo, que vai até o portão). Atrás do muro amarelo é "fora" da vila.
    // Cada retângulo, visto de cima: a = frente-esquerda, b = frente-direita,
    // c = fundo-direita, d = fundo-esquerda. A foto das pedras se repete a cada 5 unidades.
    auto floor = std::make_unique<Mesh>(chao);
    floor->addRectangle({6.0f, 1.0f, 31.0f}, {31.0f, 1.0f, 31.0f}, {31.0f, 1.0f, 1.0f},
                        {6.0f, 1.0f, 1.0f}, 5.0f, 5.0f);
    floor->addRectangle({1.0f, 1.0f, 31.0f}, {6.0f, 1.0f, 31.0f}, {6.0f, 1.0f, 24.0f},
                        {1.0f, 1.0f, 24.0f}, 5.0f, 5.0f);
    add(std::move(floor), "Chão de pedras do pátio");

    // ---------------------------------------------------------------- casa 14
    auto casa14 = std::make_unique<Mesh>(laranja);
    casa14->addBox({9.0f, 1.0f, 1.0f}, {16.5f, 5.5f, 9.0f}, 3.0f, 3.0f);
    add(std::move(casa14), "Casa 14: paredes");

    auto barra = std::make_unique<Mesh>(vinho);
    barra->addBox({9.0f, 1.0f, 9.0f}, {16.5f, 2.6f, 9.06f}, 3.0f, 3.0f);
    add(std::move(barra), "Casa 14: barra vinho");

    auto porta14 = std::make_unique<Mesh>(madeira);
    porta14->addBox({13.2f, 1.0f, 9.0f}, {14.5f, 3.5f, 9.12f}, 1.3f, 2.5f);
    add(std::move(porta14), "Casa 14: porta");
    // Número pintado na porta, 5 mm à frente dela (porta virada para +z).
    auto numero14 = std::make_unique<Mesh>(tinta);
    addDoorNumber(*numero14, "14", {13.85f, 2.95f, 9.125f}, {1.0f, 0.0f, 0.0f}, 0.28f);
    add(std::move(numero14), "Casa 14: número da porta");

    auto janela14 = std::make_unique<Mesh>(madeira);
    addWindowFrame(*janela14, 10.2f, 2.8f, 12.2f, 4.4f, 9.0f);
    add(std::move(janela14), "Casa 14: janela (moldura)");
    auto vidro14 = std::make_unique<Mesh>(vidro);
    vidro14->addBox({10.35f, 2.95f, 9.1f}, {12.05f, 4.25f, 9.12f}, 1.0f, 1.0f);
    add(std::move(vidro14), "Casa 14: janela (vidro)");

    // ---------------------------------------------------------------- casa 71
    auto casa71 = std::make_unique<Mesh>(amarelo);
    casa71->addBox({16.5f, 1.0f, 1.0f}, {23.0f, 5.5f, 8.4f}, 3.0f, 3.0f);
    // A lateral direita (x = 23) aparece: fechamos o espaço entre a parede e o
    // telhado inclinado com um trapézio (olhando de +x, a direita é -z).
    casa71->addRectangle({23.0f, 5.5f, 8.4f}, {23.0f, 5.5f, 1.0f}, {23.0f, 6.6f, 1.0f},
                         {23.0f, 5.635f, 8.4f}, 3.0f, 3.0f);
    add(std::move(casa71), "Casa 71: paredes");

    auto porta71 = std::make_unique<Mesh>(madeira);
    porta71->addBox({17.3f, 1.0f, 8.4f}, {18.4f, 3.4f, 8.52f}, 1.1f, 2.4f);
    add(std::move(porta71), "Casa 71: porta");
    auto numero71 = std::make_unique<Mesh>(tinta);
    addDoorNumber(*numero71, "71", {17.85f, 2.85f, 8.525f}, {1.0f, 0.0f, 0.0f}, 0.28f);
    add(std::move(numero71), "Casa 71: número da porta");

    auto janela71 = std::make_unique<Mesh>(madeira);
    addWindowFrame(*janela71, 19.6f, 2.8f, 21.6f, 4.4f, 8.4f);
    add(std::move(janela71), "Casa 71: janela (moldura)");
    auto vidro71 = std::make_unique<Mesh>(vidro);
    vidro71->addBox({19.75f, 2.95f, 8.5f}, {21.45f, 4.25f, 8.52f}, 1.0f, 1.0f);
    add(std::move(vidro71), "Casa 71: janela (vidro)");

    // ---------------------------------------------------------------- telhado
    // Uma água só, caindo para a frente. Visto de cima: a = frente-esquerda,
    // b = frente-direita, c = fundo-direita, d = fundo-esquerda; as fileiras de
    // telha (direção v, de a para d) sobem o telhado.
    auto telhado = std::make_unique<Mesh>(telha);
    telhado->addRectangle({8.8f, 5.4f, 10.2f}, {23.2f, 5.4f, 10.2f}, {23.2f, 6.6f, 1.0f},
                          {8.8f, 6.6f, 1.0f}, 3.0f, 3.0f);
    telhado->addRectangle({8.8f, 5.25f, 10.2f}, {23.2f, 5.25f, 10.2f}, {23.2f, 5.4f, 10.2f},
                          {8.8f, 5.4f, 10.2f}, 3.0f, 3.0f);
    add(std::move(telhado), "Telhado de telhas das casas 14 e 71");

    // ---------------------------------------------------------------- escada
    // Sete degraus de 1 unidade de fundo e 0,5 de altura, maciços (do chão até o
    // topo de cada um), e o patamar na frente da porta da casa 23.
    auto degraus = std::make_unique<Mesh>(escada);
    for (int i = 0; i < 7; ++i) {
        const float frente = 19.0f - static_cast<float>(i);
        const float topo = 1.5f + 0.5f * static_cast<float>(i);
        degraus->addBox({6.3f, 1.0f, frente - 1.0f}, {8.3f, topo, frente}, 1.5f, 1.5f);
    }
    degraus->addBox({6.3f, 1.0f, 10.0f}, {8.6f, 5.0f, 12.0f}, 1.5f, 1.5f);
    add(std::move(degraus), "Escada: degraus até a casa 23");

    // Corrimão por CISALHAMENTO. O modelo é uma barra reta e deitada, ao longo de z:
    //     x de 0 a 0,08, y de 0 a 0,08, z de 0 a 7,3.
    // O cisalhamento y' = y + (-0,5) z inclina a barra: a cada unidade em z, ela
    // desce 0,5 (a mesma inclinação dos degraus: 0,5 de altura por 1 de fundo).
    // As pontas continuam verticais, como num corrimão de verdade.
    // Depois a translação leva a ponta alta para o patamar (z = 12, y = 5,7).
    models_.push_back(std::make_unique<Mesh>(corrimao));
    Mesh& barraReta = static_cast<Mesh&>(*models_.back());
    barraReta.addBox({0.0f, 0.0f, 0.0f}, {0.08f, 0.08f, 7.3f}, 1.0f, 1.0f);
    const Matrix4 cisalhamento = Matrix4::shear(0.0f, 0.0f, 0.0f, -0.5f, 0.0f, 0.0f);
    const Matrix4 corrimaoNoMundo =
        Matrix4::translation({8.24f, 5.7f, 12.0f}) * cisalhamento;
    add(std::make_unique<TransformedObject>(barraReta, corrimaoNoMundo),
        "Escada: corrimão (cisalhamento)");

    // Pilares do corrimão, um no meio de cada degrau, com 0,95 de altura.
    for (int i = 0; i < 7; ++i) {
        const float topo = 1.5f + 0.5f * static_cast<float>(i);
        const float meio = 18.5f - static_cast<float>(i);
        add(std::make_unique<Cylinder>(Vector3(8.28f, topo, meio), Vector3(0.0f, 1.0f, 0.0f),
                                       0.95f, 0.035f, corrimao),
            "Escada: pilar " + std::to_string(i + 1));
    }
    // Grade do patamar, na mesma altura do fim do corrimão.
    auto grade = std::make_unique<Mesh>(corrimao);
    grade->addBox({8.46f, 5.7f, 10.1f}, {8.54f, 5.78f, 12.0f}, 1.0f, 1.0f);
    add(std::move(grade), "Escada: grade do patamar");
    add(std::make_unique<Cylinder>(Vector3(8.5f, 5.0f, 10.2f), Vector3(0.0f, 1.0f, 0.0f),
                                   0.75f, 0.035f, corrimao),
        "Escada: pilar do patamar");

    // ---------------------------------------------------------------- muro do fundo
    // Atrás do quintal da árvore (do lado da casa 71 até o muro da direita).
    auto muro = std::make_unique<Mesh>(tijolo);
    muro->addBox({23.0f, 1.0f, 1.0f}, {30.6f, 4.5f, 1.4f}, 2.0f, 1.0f);
    add(std::move(muro), "Muro do fundo");

    // ---------------------------------------------------------------- bujões (TRANSLAÇÃO)
    // Um bujão modelo na origem: corpo (cilindro), topo arredondado (esfera do
    // mesmo raio, só a metade de cima aparece) e a válvula (cilindro fino).
    // Cada bujão do pátio é o MESMO modelo levado para outro lugar pela matriz
    // de translação T(p): o raio volta para o modelo com T^-1 = T(-p).
    models_.push_back(std::make_unique<Cylinder>(Vector3(0.0f, 0.0f, 0.0f),
                                                 Vector3(0.0f, 1.0f, 0.0f), 1.0f, 0.3f, bujao));
    const Object& corpo = *models_.back();
    models_.push_back(std::make_unique<Sphere>(Vector3(0.0f, 1.0f, 0.0f), 0.3f, bujao));
    const Object& topo = *models_.back();
    models_.push_back(std::make_unique<Cylinder>(Vector3(0.0f, 1.25f, 0.0f),
                                                 Vector3(0.0f, 1.0f, 0.0f), 0.15f, 0.08f, ferro));
    const Object& valvula = *models_.back();

    const Vector3 lugares[3] = {{11.9f, 1.0f, 10.0f}, {12.6f, 1.0f, 10.25f},
                                {19.0f, 1.0f, 9.1f}};
    for (int i = 0; i < 3; ++i) {
        const Matrix4 translacao = Matrix4::translation(lugares[i]);
        const std::string nome = "Bujão de gás " + std::to_string(i + 1) + " (translação)";
        add(std::make_unique<TransformedObject>(corpo, translacao), nome);
        add(std::make_unique<TransformedObject>(topo, translacao), nome + ": topo");
        add(std::make_unique<TransformedObject>(valvula, translacao), nome + ": válvula");
    }

    // ---------------------------------------------------------------- luminária
    // Cúpula em cone entre as casas 14 e 71, presa à parede por um braço.
    // A luz spot fica logo ABAIXO da cúpula: se ficasse dentro, a própria cúpula
    // bloquearia os raios de sombra e tudo ficaria escuro.
    add(std::make_unique<Cone>(Vector3(16.6f, 4.9f, 9.75f), Vector3(0.0f, 1.0f, 0.0f),
                               0.35f, 0.32f, luminaria),
        "Luminária (cone)");
    add(std::make_unique<Cylinder>(Vector3(16.6f, 5.1f, 8.4f), Vector3(0.0f, 0.0f, 1.0f),
                                   1.35f, 0.03f, ferro),
        "Luminária: braço");

    // ---------------------------------------------------------------- luzes
    // Ambiente: clareia um pouco as partes na sombra.
    lights_.push_back(std::make_unique<AmbientLight>(Color(0.28f, 0.28f, 0.30f)));
    // Direcional: o sol, vindo do alto, da frente e um pouco da esquerda
    // (o vetor é a direção do ponto ATÉ a luz).
    lights_.push_back(std::make_unique<DirectionalLight>(Vector3(-0.3f, 1.0f, 0.75f),
                                                         Color(0.58f, 0.55f, 0.50f)));
    // Pontual: uma luz alta sobre o meio do pátio; ilumina as paredes dos dois
    // lados (o muro amarelo e a frente da casa 72), que o sol pega pouco.
    lights_.push_back(std::make_unique<PointLight>(Vector3(15.0f, 11.0f, 19.0f),
                                                   Color(0.36f, 0.36f, 0.38f)));
    // Spot: a luminária, apontando para baixo e para a frente (portas 14 e 71).
    lights_.push_back(std::make_unique<SpotLight>(Vector3(16.6f, 4.75f, 9.75f),
                                                  Vector3(0.0f, -1.0f, 0.55f), 0.5f, 0.85f,
                                                  Color(0.90f, 0.75f, 0.45f)));
}

CenarioArthur::CenarioArthur(const std::string& objFilename, float objScale) {
    ImportedObjScene imported = objScale > 0.0f
                                    ? loadObjScene(objFilename, objScale)
                                    : loadObjSceneFitted(objFilename, kPatioSize);
    textures_ = std::move(imported.textures);
    materials_ = std::move(imported.materials);
    for (auto& object : imported.objects) {
        add(std::move(object), "Objeto importado " + std::to_string(objects_.size() + 1));
    }
    addLightsForBounds(lights_, imported.minimum, imported.maximum);
}

std::vector<const Object*> CenarioArthur::objectPointers() const {
    std::vector<const Object*> result;
    result.reserve(objects_.size());
    for (const auto& object : objects_) {
        result.push_back(object.get());
    }
    return result;
}

std::vector<const Light*> CenarioArthur::lightPointers() const {
    std::vector<const Light*> result;
    result.reserve(lights_.size());
    for (const auto& light : lights_) {
        result.push_back(light.get());
    }
    return result;
}
