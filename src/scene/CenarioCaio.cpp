#include "scene/CenarioCaio.h"

#include "core/Vector3.h"
#include "lights/PointLight.h"
#include "materials/ImageTexture.h"
#include "materials/MaterialCatalog.h"
#include "objects/Cone.h"
#include "objects/Cylinder.h"
#include "objects/Mesh.h"
#include "objects/Sphere.h"
#include "scene/TexturePath.h"
#include "transform/Matrix4.h"
#include "transform/Quaternion.h"
#include "transform/TransformedObject.h"

#include <cmath>
#include <memory>
#include <string>
#include <utility>

// Medidas (em unidades do mundo, ~1 metro):
//   Casa 72:  x de 23 a 31, z de 12 a 28, de frente para o pátio (face x = 23).
//   Portão:   no fim do corredor de entrada, à esquerda (x = 1, z de 24,5 a 30,8).
//   Árvore:   no quintal do fundo à direita (x = 27, z = 6).
//   Muro:     lado direito do quintal (x de 30,6 a 31).

namespace {

const float kPi = 3.14159265f;

float degreesToRadians(float degrees) {
    return degrees * kPi / 180.0f;
}

}  // namespace

void CenarioCaio::add(std::unique_ptr<Object> object, const std::string& name) {
    objects_.push_back(std::move(object));
    names_.push_back(name);
}

void CenarioCaio::linkMirror(int original, int mirror, const Vector3& planeNormal) {
    MirrorLink link;
    link.original = original;
    link.mirror = mirror;
    link.planeNormal = planeNormal;
    mirrorLinks_.push_back(link);
}

const Material* CenarioCaio::keep(const Material& material) {
    materials_.push_back(std::make_unique<Material>(material));
    return materials_.back().get();
}

const Texture* CenarioCaio::loadTexture(const std::string& file) {
    textures_.push_back(std::make_unique<ImageTexture>(texturePath(file)));
    return textures_.back().get();
}

CenarioCaio::CenarioCaio() {
    // ---------------------------------------------------------------- texturas
    const Texture* concreto = loadTexture("concrete.ppm");
    const Texture* zinco = loadTexture("corrugated.ppm");
    const Texture* tabuas = loadTexture("planks.ppm");
    const Texture* tabuasClaras = loadTexture("lightplanks.ppm");
    const Texture* tijolos = loadTexture("bricks.ppm");

    // ---------------------------------------------------------------- materiais
    const Material* parede = keep(matteMaterial(Color(2.0f, 2.0f, 2.05f), concreto));
    const Material* telhado = keep(Material(Color(1.0f, 1.0f, 1.0f), Color(1.0f, 1.0f, 1.0f),
                                            Color(0.4f, 0.4f, 0.4f), 25.0f, zinco));
    const Material* madeira = keep(woodMaterial(Color(1.0f, 1.0f, 1.0f), tabuas));
    const Material* caixote = keep(woodMaterial(Color(1.0f, 1.0f, 1.0f), tabuasClaras));
    const Material* vidro = keep(plasticMaterial(Color(0.25f, 0.35f, 0.42f), nullptr));
    const Material* latao = keep(metalMaterial(Color(0.85f, 0.70f, 0.30f), nullptr));
    const Material* ferro = keep(metalMaterial(Color(0.25f, 0.25f, 0.28f), nullptr));
    const Material* tijolo = keep(matteMaterial(Color(1.0f, 1.0f, 1.0f), tijolos));
    const Material* balde = keep(plasticMaterial(Color(0.15f, 0.35f, 0.75f), nullptr));
    const Material* tronco = keep(woodMaterial(Color(0.42f, 0.27f, 0.15f), nullptr));
    const Material* folhas = keep(matteMaterial(Color(0.18f, 0.45f, 0.16f), nullptr));
    // A lâmpada "acende" com um ka bem alto: só a luz ambiente já a deixa clara.
    const Material* lampada = keep(Material(Color(4.0f, 3.8f, 3.2f), Color(1.0f, 0.95f, 0.8f),
                                            Color(0.5f, 0.5f, 0.5f), 50.0f, nullptr));

    // ---------------------------------------------------------------- casa 72
    auto casa = std::make_unique<Mesh>(parede);
    casa->addBox({23.0f, 1.0f, 12.0f}, {31.0f, 5.2f, 28.0f}, 3.0f, 3.0f);
    // O telhado cai para o pátio (6,4 em x = 31 até 5,3 em x = 22,2): fechamos o
    // espaço entre o topo das paredes e o telhado nas laterais e no fundo.
    casa->addRectangle({31.0f, 5.2f, 12.0f}, {23.0f, 5.2f, 12.0f}, {23.0f, 5.4f, 12.0f},
                       {31.0f, 6.4f, 12.0f}, 3.0f, 3.0f);
    casa->addRectangle({23.0f, 5.2f, 28.0f}, {31.0f, 5.2f, 28.0f}, {31.0f, 6.4f, 28.0f},
                       {23.0f, 5.4f, 28.0f}, 3.0f, 3.0f);
    casa->addRectangle({31.0f, 5.2f, 28.0f}, {31.0f, 5.2f, 12.0f}, {31.0f, 6.4f, 12.0f},
                       {31.0f, 6.4f, 28.0f}, 3.0f, 3.0f);
    add(std::move(casa), "Casa 72: paredes");

    // Telhado de zinco: a -> b corre pela beirada (z) e a -> d sobe o telhado,
    // então as ondas da textura descem o telhado, como numa telha de verdade.
    auto zincoTelhado = std::make_unique<Mesh>(telhado);
    zincoTelhado->addRectangle({22.2f, 5.3f, 11.6f}, {22.2f, 5.3f, 28.4f},
                               {31.0f, 6.4f, 28.4f}, {31.0f, 6.4f, 11.6f}, 3.0f, 3.0f);
    zincoTelhado->addRectangle({22.2f, 5.15f, 11.6f}, {22.2f, 5.15f, 28.4f},
                               {22.2f, 5.3f, 28.4f}, {22.2f, 5.3f, 11.6f}, 3.0f, 3.0f);
    add(std::move(zincoTelhado), "Casa 72: telhado de zinco");

    auto porta = std::make_unique<Mesh>(madeira);
    porta->addBox({22.88f, 1.0f, 19.4f}, {23.0f, 3.5f, 20.7f}, 1.3f, 2.5f);
    add(std::move(porta), "Casa 72: porta");
    add(std::make_unique<Sphere>(Vector3(22.84f, 2.2f, 20.45f), 0.06f, latao),
        "Casa 72: maçaneta");
    // Janela da esquerda: só o vidro, uma placa fina (3 cm) colada na parede
    // (a face da casa é x = 23).
    auto vidroJanela = std::make_unique<Mesh>(vidro);
    vidroJanela->addBox({22.97f, 2.6f, 15.4f}, {23.0f, 4.3f, 17.2f}, 1.0f, 1.0f);
    const Object& vidroEsquerdo = *vidroJanela;
    // Guarda a posição na lista: o espelho vai ficar ligado a ela.
    const int indiceVidro = static_cast<int>(objects_.size());
    add(std::move(vidroJanela), "Casa 72: janela da esquerda");

    // Janela da direita por ESPELHO: o reflexo da janela da esquerda no plano
    // z = 20,05 (o meio da porta). Um ponto a uma distância s antes do plano
    // vai para a mesma distância s depois dele: z' = 2 * 20,05 - z.
    //     vidro z de 15,4 a 17,2  ->  z de 22,9 a 24,7
    const Matrix4 espelhoDaPorta =
        Matrix4::reflection(Vector3(0.0f, 0.0f, 20.05f), Vector3(0.0f, 0.0f, 1.0f));
    linkMirror(indiceVidro, static_cast<int>(objects_.size()), Vector3(0.0f, 0.0f, 1.0f));
    add(std::make_unique<TransformedObject>(vidroEsquerdo, espelhoDaPorta),
        "Casa 72: janela da direita (espelho da esquerda)");

    // ---------------------------------------------------------------- portão
    // Folha da esquerda: uma placa lisa de madeira e a maçaneta (encostada na
    // face do lado do pátio, x = 1,25) perto da borda que abre.
    auto folha = std::make_unique<Mesh>(madeira);
    folha->addBox({1.0f, 1.0f, 24.5f}, {1.25f, 5.2f, 27.65f}, 1.6f, 2.1f);
    auto macaneta = std::make_unique<Sphere>(Vector3(1.31f, 3.1f, 27.2f), 0.07f, latao);
    const Object& folhaEsquerda = *folha;
    const Object& macanetaEsquerda = *macaneta;
    const int indiceFolha = static_cast<int>(objects_.size());
    add(std::move(folha), "Portão: folha da esquerda");
    const int indiceMacaneta = static_cast<int>(objects_.size());
    add(std::move(macaneta), "Portão: maçaneta da esquerda");

    // Folha da direita por ESPELHO no plano z = 27,65 (o meio do portão):
    // a maçaneta também é refletida e fica perto da outra borda que abre.
    const Matrix4 espelhoDoPortao =
        Matrix4::reflection(Vector3(0.0f, 0.0f, 27.65f), Vector3(0.0f, 0.0f, 1.0f));
    linkMirror(indiceFolha, static_cast<int>(objects_.size()), Vector3(0.0f, 0.0f, 1.0f));
    add(std::make_unique<TransformedObject>(folhaEsquerda, espelhoDoPortao),
        "Portão: folha da direita (espelho)");
    linkMirror(indiceMacaneta, static_cast<int>(objects_.size()), Vector3(0.0f, 0.0f, 1.0f));
    add(std::make_unique<TransformedObject>(macanetaEsquerda, espelhoDoPortao),
        "Portão: maçaneta da direita (espelho)");

    // ---------------------------------------------------------------- caixotes (ROTAÇÃO EM Y)
    // Um caixote modelo centrado na origem (x de -0,45 a 0,45, z de -0,35 a 0,35).
    // Cada caixote do pátio é o modelo girado em torno do eixo y e depois levado
    // ao lugar:   M = T(p) * Ry(ângulo)    (primeiro gira, depois translada).
    // O giro em torno de y muda só x e z:
    //     x' =  x cos(a) + z sen(a)
    //     z' = -x sen(a) + z cos(a)
    // (As coordenadas negativas são só do modelo: no mundo tudo fica no 1º octante.)
    models_.push_back(std::make_unique<Mesh>(caixote));
    Mesh& caixa = static_cast<Mesh&>(*models_.back());
    caixa.addBox({-0.45f, 0.0f, -0.35f}, {0.45f, 0.6f, 0.35f}, 0.9f, 0.6f);

    const Vector3 lugares[4] = {{21.6f, 1.0f, 26.6f}, {21.6f, 1.6f, 26.6f},
                                {21.7f, 1.0f, 22.6f}, {21.9f, 1.0f, 14.0f}};
    const float angulos[4] = {20.0f, -15.0f, 8.0f, -25.0f};
    for (int i = 0; i < 4; ++i) {
        const Matrix4 giro = Matrix4::rotationY(degreesToRadians(angulos[i]));
        const Matrix4 noMundo = Matrix4::translation(lugares[i]) * giro;
        add(std::make_unique<TransformedObject>(caixa, noMundo),
            "Caixote " + std::to_string(i + 1) + " (rotação em y)");
    }

    // ---------------------------------------------------------------- balde caído (QUATÉRNIO)
    // O modelo é um balde em pé, centrado na origem (eixo y, de y = -0,3 a 0,3).
    // Para deitá-lo no chão, giramos 90 graus em torno de um eixo QUALQUER,
    // horizontal e na diagonal: (cos 30°, 0, sen 30°). O quatérnio do giro é
    //     q = (sen(45°) * eixo, cos(45°))
    // e a matriz de rotação sai de q. Depois o balde desce até encostar no chão:
    // deitado, o ponto mais baixo fica a um raio (0,22) abaixo do eixo.
    models_.push_back(std::make_unique<Cylinder>(Vector3(0.0f, -0.3f, 0.0f),
                                                 Vector3(0.0f, 1.0f, 0.0f), 0.6f, 0.22f, balde));
    const Object& baldeEmPe = *models_.back();
    const Vector3 eixoDiagonal(std::cos(degreesToRadians(30.0f)), 0.0f,
                               std::sin(degreesToRadians(30.0f)));
    const Quaternion giroDoBalde = Quaternion::fromAxisAngle(eixoDiagonal, degreesToRadians(90.0f));
    const Matrix4 baldeNoMundo =
        Matrix4::translation({20.6f, 1.22f, 15.6f}) * Matrix4::rotation(giroDoBalde);
    add(std::make_unique<TransformedObject>(baldeEmPe, baldeNoMundo),
        "Balde caído (rotação por quatérnio)");

    // ---------------------------------------------------------------- árvore
    add(std::make_unique<Cylinder>(Vector3(27.0f, 1.0f, 6.0f), Vector3(0.0f, 1.0f, 0.0f), 3.6f,
                                   0.35f, tronco),
        "Árvore: tronco");
    add(std::make_unique<Sphere>(Vector3(27.0f, 5.6f, 6.0f), 2.0f, folhas), "Árvore: copa");
    add(std::make_unique<Sphere>(Vector3(25.9f, 5.0f, 6.9f), 1.3f, folhas),
        "Árvore: folhagem da esquerda");
    add(std::make_unique<Sphere>(Vector3(28.2f, 5.1f, 5.3f), 1.35f, folhas),
        "Árvore: folhagem da direita");

    // ---------------------------------------------------------------- muro da direita
    auto muro = std::make_unique<Mesh>(tijolo);
    muro->addBox({30.6f, 1.0f, 1.4f}, {31.0f, 4.5f, 12.0f}, 2.0f, 1.0f);
    add(std::move(muro), "Muro da direita");

    // ---------------------------------------------------------------- poste de luz
    // O poste fica ao lado da lâmpada (num braço), para não ficar no caminho dos
    // raios de sombra; a luz pontual fica logo abaixo da lâmpada.
    add(std::make_unique<Cylinder>(Vector3(20.3f, 1.0f, 27.5f), Vector3(0.0f, 1.0f, 0.0f), 5.9f,
                                   0.08f, ferro),
        "Poste: haste");
    add(std::make_unique<Cylinder>(Vector3(20.3f, 6.85f, 27.5f), Vector3(-1.0f, 0.0f, 0.0f), 0.8f,
                                   0.04f, ferro),
        "Poste: braço");
    add(std::make_unique<Cone>(Vector3(19.5f, 6.6f, 27.5f), Vector3(0.0f, 1.0f, 0.0f), 0.35f, 0.3f,
                               ferro),
        "Poste: cúpula (cone)");
    add(std::make_unique<Sphere>(Vector3(19.5f, 6.5f, 27.5f), 0.12f, lampada), "Poste: lâmpada");
    // Intensidade quente (mais vermelho que azul), da mesma força do spot da
    // luminária; antes era 0,40 / 0,34 / 0,24 e quase não aparecia de dia.
    lights_.push_back(std::make_unique<PointLight>(Vector3(19.5f, 6.25f, 27.5f),
                                                   Color(0.90f, 0.77f, 0.54f)));
}

std::vector<const Light*> CenarioCaio::lightPointers() const {
    std::vector<const Light*> result;
    for (const auto& light : lights_) {
        result.push_back(light.get());
    }
    return result;
}

std::vector<const Object*> CenarioCaio::objectPointers() const {
    std::vector<const Object*> result;
    result.reserve(objects_.size());
    for (const auto& object : objects_) {
        result.push_back(object.get());
    }
    return result;
}
