#include "scene/CenarioIuri.h"

#include "materials/ImageTexture.h"
#include "materials/MaterialCatalog.h"
#include "materials/RepeatedTexture.h"
#include "objects/Cylinder.h"
#include "objects/Mesh.h"
#include "objects/Sphere.h"
#include "scene/DoorNumber.h"
#include "scene/TexturePath.h"
#include "transform/Matrix4.h"
#include "transform/TransformedObject.h"

// Medidas (em unidades do mundo, ~1 metro):
//   Casa 23:     x de 1 a 9, z de 1 a 10, dois andares (y de 1 a 9).
//                A porta fica no andar de cima, de frente para o pátio (z = 10),
//                bem no alto da escada do Arthur (patamar em y = 5).
//   Muro amarelo: um trecho ao longo de z (x de 6 a 6,3, z de 10 a 24,3) e outro
//                ao longo de x (z de 24 a 24,3), formando o corredor da entrada,
//                que termina no portão do Caio (x = 1).
//   Tanque:      na frente da casa 14 (z = 9), ao lado do patamar da escada.
//   Barril e bola: no pátio, na frente da escada.

CenarioIuri::CenarioIuri() {
    // Se algo der errado no meio (por exemplo, uma textura que não abre),
    // apagamos o que já foi criado antes de repassar o erro.
    try {
        build();
    } catch (...) {
        clear();
        throw;
    }
}

CenarioIuri::~CenarioIuri() {
    clear();
}

void CenarioIuri::clear() {
    for (int i = 0; i < (int)objects_.size(); i++) {
        delete objects_[i];
    }
    for (int i = 0; i < (int)models_.size(); i++) {
        delete models_[i];
    }
    for (int i = 0; i < (int)materials_.size(); i++) {
        delete materials_[i];
    }
    for (int i = 0; i < (int)textures_.size(); i++) {
        delete textures_[i];
    }
    objects_.clear();
    models_.clear();
    materials_.clear();
    textures_.clear();
    names_.clear();
}

Texture* CenarioIuri::addTexture(Texture* texture) {
    textures_.push_back(texture);
    return texture;
}

const Material* CenarioIuri::addMaterial(const Material& material) {
    // O catálogo devolve o material por valor; guardamos uma cópia nossa,
    // que fica no mesmo endereço até o fim (os objetos guardam esse endereço).
    Material* copia = new Material(material);
    materials_.push_back(copia);
    return copia;
}

void CenarioIuri::add(Object* object, const std::string& name) {
    objects_.push_back(object);
    names_.push_back(name);
}

Object* CenarioIuri::addModel(Object* model) {
    models_.push_back(model);
    return model;
}

void CenarioIuri::build() {
    // ------------------------------------------------------------ texturas
    Texture* reboco = addTexture(new ImageTexture(texturePath("plaster.ppm")));
    Texture* tabuas = addTexture(new ImageTexture(texturePath("planks.ppm")));
    Texture* tijolos = addTexture(new ImageTexture(texturePath("bricks.ppm")));
    Texture* concreto = addTexture(new ImageTexture(texturePath("concrete.ppm")));
    Texture* zinco = addTexture(new ImageTexture(texturePath("corrugated_light.ppm")));

    // No barril, as tábuas da imagem (deitadas) precisam ficar em pé:
    // trocamos u com v e repetimos 2 vezes na volta.
    Texture* aduelas = addTexture(new RepeatedTexture(tabuas, 1.0f, 2.0f, true));

    // ------------------------------------------------------------ materiais
    // Os quatro tipos do catálogo: fosco, madeira, plástico e metal.
    // Com textura, a cor multiplica a textura: o reboco é quase branco, então
    // a mesma imagem vira parede vinho ou amarela só mudando a cor.
    const Material* paredeVinho = addMaterial(matteMaterial(Color(0.62f, 0.16f, 0.14f), reboco));
    const Material* paredeAmarela = addMaterial(matteMaterial(Color(1.0f, 0.84f, 0.32f), reboco));
    const Material* tijolo = addMaterial(matteMaterial(Color(1.0f, 1.0f, 1.0f), tijolos));
    const Material* cimento = addMaterial(matteMaterial(Color(1.25f, 1.25f, 1.25f), concreto));
    const Material* agua = addMaterial(plasticMaterial(Color(0.10f, 0.14f, 0.18f), nullptr));
    const Material* porta = addMaterial(woodMaterial(Color(1.0f, 1.0f, 1.0f), tabuas));
    const Material* barril = addMaterial(woodMaterial(Color(1.15f, 1.0f, 0.85f), aduelas));
    const Material* vidro = addMaterial(plasticMaterial(Color(0.25f, 0.35f, 0.42f), nullptr));
    const Material* bola = addMaterial(plasticMaterial(Color(0.90f, 0.12f, 0.10f), nullptr));
    const Material* ferro = addMaterial(metalMaterial(Color(0.75f, 0.75f, 0.78f), nullptr));
    const Material* tinta = addMaterial(matteMaterial(Color(0.95f, 0.95f, 0.90f), nullptr));
    // Telha de zinco: cor da textura e um brilho médio (não é madeira nem metal polido).
    const Material* telhaZinco = addMaterial(Material(Color(1.0f, 1.0f, 1.0f),
                                                      Color(1.0f, 1.0f, 1.0f),
                                                      Color(0.35f, 0.35f, 0.35f), 30.0f, zinco));

    // ------------------------------------------------------------ casa 23
    Mesh* casa = new Mesh(paredeVinho);
    add(casa, "Casa 23: paredes");
    casa->addBox(Vector3(1.0f, 1.0f, 1.0f), Vector3(9.0f, 9.0f, 10.0f), 3.0f, 3.0f);

    // Porta no andar de cima (o patamar da escada fica em y = 5).
    // tileWidth e tileHeight iguais ao tamanho da porta: a imagem aparece uma vez.
    Mesh* porta23 = new Mesh(porta);
    add(porta23, "Casa 23: porta");
    porta23->addBox(Vector3(6.8f, 5.0f, 10.0f), Vector3(8.1f, 7.4f, 10.1f), 1.3f, 2.4f);

    // O número 23 pintado de branco na porta (5 mm à frente da madeira).
    // A porta está virada para +z: a direita de quem olha é +x.
    Mesh* numero = new Mesh(tinta);
    add(numero, "Casa 23: número da porta");
    addDoorNumber(*numero, "23", Vector3(7.45f, 6.85f, 10.105f), Vector3(1.0f, 0.0f, 0.0f), 0.28f);

    // Janela do andar de cima: moldura com uma cruz de madeira e o vidro.
    Mesh* moldura = new Mesh(porta);
    add(moldura, "Casa 23: janela (moldura)");
    moldura->addBox(Vector3(2.6f, 6.0f, 10.0f), Vector3(4.4f, 7.6f, 10.08f), 1.8f, 1.6f);
    moldura->addBox(Vector3(3.47f, 6.15f, 10.1f), Vector3(3.53f, 7.45f, 10.13f), 1.0f, 1.0f);
    moldura->addBox(Vector3(2.75f, 6.77f, 10.1f), Vector3(4.25f, 6.83f, 10.13f), 1.0f, 1.0f);
    Mesh* vidroJanela = new Mesh(vidro);
    add(vidroJanela, "Casa 23: janela (vidro)");
    vidroJanela->addBox(Vector3(2.75f, 6.15f, 10.08f), Vector3(4.25f, 7.45f, 10.1f), 1.0f, 1.0f);

    // Telhado de zinco, um pouco inclinado para a frente: 9,55 no fundo e 9,15
    // na frente. As ondas da textura correm "morro abaixo" (direção a -> d).
    Mesh* telhado = new Mesh(telhaZinco);
    add(telhado, "Casa 23: telhado de zinco");
    telhado->addRectangle(Vector3(1.0f, 9.15f, 10.5f), Vector3(9.3f, 9.15f, 10.5f),
                          Vector3(9.3f, 9.55f, 1.0f), Vector3(1.0f, 9.55f, 1.0f), 2.5f, 2.5f);
    // Beirada da frente e do lado direito (fecham a espessura do telhado).
    telhado->addRectangle(Vector3(1.0f, 9.0f, 10.5f), Vector3(9.3f, 9.0f, 10.5f),
                          Vector3(9.3f, 9.15f, 10.5f), Vector3(1.0f, 9.15f, 10.5f), 2.5f, 2.5f);
    telhado->addRectangle(Vector3(9.3f, 9.0f, 10.5f), Vector3(9.3f, 9.0f, 1.0f),
                          Vector3(9.3f, 9.55f, 1.0f), Vector3(9.3f, 9.15f, 10.5f), 2.5f, 2.5f);

    // ------------------------------------------------------------ muro amarelo
    Mesh* muro = new Mesh(paredeAmarela);
    add(muro, "Muro amarelo");
    muro->addBox(Vector3(6.0f, 1.0f, 10.0f), Vector3(6.3f, 7.0f, 24.3f), 3.0f, 3.0f);
    muro->addBox(Vector3(1.0f, 1.0f, 24.0f), Vector3(6.0f, 7.0f, 24.3f), 3.0f, 3.0f);

    // Reboco caído mostrando os tijolos: dois retângulos colados na face do
    // muro que dá para o pátio (x = 6,3, normal +x; olhando de frente, a
    // direita é -z). Dois pedaços para o buraco não ficar retinho.
    Mesh* buraco = new Mesh(tijolo);
    add(buraco, "Muro amarelo: tijolos aparecendo");
    buraco->addRectangle(Vector3(6.31f, 2.2f, 22.4f), Vector3(6.31f, 2.2f, 20.6f),
                         Vector3(6.31f, 3.4f, 20.6f), Vector3(6.31f, 3.4f, 22.4f), 1.6f, 0.8f);
    buraco->addRectangle(Vector3(6.31f, 3.4f, 22.0f), Vector3(6.31f, 3.4f, 21.0f),
                         Vector3(6.31f, 3.8f, 21.0f), Vector3(6.31f, 3.8f, 22.0f), 1.6f, 0.8f);

    // Torneira: um cano que sobe junto do muro e uma bica inclinada.
    // O cilindro aceita um eixo qualquer, então a bica é só outro cilindro.
    add(new Cylinder(Vector3(6.42f, 1.0f, 23.4f), Vector3(0.0f, 1.0f, 0.0f), 1.25f, 0.04f, ferro),
        "Torneira do muro: cano");
    add(new Cylinder(Vector3(6.42f, 2.2f, 23.4f), Vector3(1.0f, -0.35f, 0.0f), 0.3f, 0.035f, ferro),
        "Torneira do muro: bica");
    add(new Sphere(Vector3(6.42f, 2.32f, 23.4f), 0.06f, ferro), "Torneira do muro: registro");

    // ------------------------------------------------------------ tanque
    Mesh* tanque = new Mesh(cimento);
    add(tanque, "Tanque (de lavar roupa)");
    tanque->addBox(Vector3(9.2f, 1.0f, 9.0f), Vector3(10.8f, 2.1f, 10.4f), 1.5f, 1.5f);
    // A "água" é um retângulo escuro e brilhante logo acima do topo do tanque.
    Mesh* bacia = new Mesh(agua);
    add(bacia, "Tanque: água");
    bacia->addRectangle(Vector3(9.35f, 2.102f, 10.25f), Vector3(10.65f, 2.102f, 10.25f),
                        Vector3(10.65f, 2.102f, 9.15f), Vector3(9.35f, 2.102f, 9.15f), 1.0f, 1.0f);
    // Duas torneiras saindo da parede da casa 14 (z = 9): um cano para a frente
    // e uma bica para baixo.
    float torneirasX[2] = {9.7f, 10.3f};
    for (int i = 0; i < 2; i++) {
        float x = torneirasX[i];
        std::string numero = std::to_string(i + 1);
        add(new Cylinder(Vector3(x, 2.75f, 9.0f), Vector3(0.0f, 0.0f, 1.0f), 0.4f, 0.035f, ferro),
            "Tanque: torneira " + numero);
        add(new Cylinder(Vector3(x, 2.75f, 9.38f), Vector3(0.0f, -1.0f, 0.0f), 0.2f, 0.03f, ferro),
            "Tanque: bica " + numero);
    }

    // ------------------------------------------------------------ barril (ESCALA)
    // O modelo é o cilindro "padrão": base na origem, eixo y, altura 1 e raio 1,
    // com dois aros de ferro um pouco mais largos (raio 1,035).
    // Depois a matriz de escala estica o modelo:
    //     S = escala(0,75; 1,5; 0,75)  -> raio 0,75 e altura 1,5
    // e a translação leva o barril para o lugar dele no pátio:
    //     M = T(10,9; 1; 16,2) * S     (primeiro escala, depois translada)
    // O TransformedObject leva o raio para o espaço do modelo com M^-1,
    // testa o cilindro padrão e traz o ponto e a normal de volta.
    Object* corpo = addModel(new Cylinder(Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f),
                                          1.0f, 1.0f, barril));
    Object* aroDeBaixo = addModel(new Cylinder(Vector3(0.0f, 0.15f, 0.0f), Vector3(0.0f, 1.0f, 0.0f),
                                               0.07f, 1.035f, ferro));
    Object* aroDeCima = addModel(new Cylinder(Vector3(0.0f, 0.78f, 0.0f), Vector3(0.0f, 1.0f, 0.0f),
                                              0.07f, 1.035f, ferro));
    Matrix4 escala = Matrix4::scale(Vector3(0.75f, 1.5f, 0.75f));
    Matrix4 lugar = Matrix4::translation(Vector3(10.9f, 1.0f, 16.2f));
    Matrix4 barrilNoMundo = lugar * escala;
    add(new TransformedObject(*corpo, barrilNoMundo), "Barril (escala 0,75 x 1,5 x 0,75)");
    add(new TransformedObject(*aroDeBaixo, barrilNoMundo), "Barril: aro de baixo");
    add(new TransformedObject(*aroDeCima, barrilNoMundo), "Barril: aro de cima");

    // ------------------------------------------------------------ bola
    // Encostada no chão: o centro fica um raio acima de y = 1.
    add(new Sphere(Vector3(12.4f, 1.33f, 18.8f), 0.33f, bola), "Bola");
}
