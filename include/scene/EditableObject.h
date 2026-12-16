#pragma once

#include "core/Color.h"
#include "core/Vector3.h"
#include "materials/Material.h"
#include "objects/Object.h"
#include "transform/Matrix4.h"

// Um objeto da cena que pode ser mexido pela interface: dá para MOVER
// (translação) e PINTAR de outra cor, sem mexer no objeto original.
//
// É um "embrulho": guarda o endereço do objeto de verdade e, no intersect,
// aplica o deslocamento e a cor nova. A Scene embrulha todos os objetos.
//
// Espelho: se este objeto for o espelho de outro (followMirror), ele também
// se move quando o original se move, só que REFLETIDO no plano do espelho.
// O próprio plano do espelho também pode andar (movePlane): é o que acontece
// quando o objeto inteiro (por exemplo, a casa com as duas janelas) é movido.
class EditableObject : public Object {
public:
    // object: o objeto de verdade. Dá erro (std::invalid_argument) se for nullptr.
    // O EditableObject não é dono dele: só guarda o endereço.
    explicit EditableObject(const Object* object);
    ~EditableObject();

    // Cada um é dono do seu material de pintura: não pode ser copiado.
    EditableObject(const EditableObject&) = delete;
    EditableObject& operator=(const EditableObject&) = delete;

    bool intersect(const Ray& ray, float tMin, float tMax, HitRecord& hit) const override;

    // ------------------------------------------------------------ translação
    // Soma delta ao deslocamento do objeto.
    void move(const Vector3& delta);
    // Espelho: move o plano do espelho junto com o resto do objeto inteiro.
    void movePlane(const Vector3& delta);
    // Volta o objeto para o lugar de origem (deslocamento zero e, se for um
    // espelho, o plano no lugar de origem).
    void resetPosition();
    // Deslocamento pedido para este objeto.
    Vector3 offset() const { return offset_; }
    // Deslocamento de verdade: o deste objeto mais, se ele for um espelho,
    // o que vem do original refletido no plano do espelho (ver o .cpp).
    Vector3 totalOffset() const;

    // ------------------------------------------------------------ rotação, escala, cisalhamento
    // Aplica uma transformação linear (rotação, escala, cisalhamento...) ao objeto,
    // feita EM TORNO do ponto pivot (em coordenadas do mundo): o pivot fica no lugar.
    // Pode ser chamada várias vezes: as transformações se acumulam.
    // Dá erro (std::invalid_argument) se a transformação não tiver inversa (por
    // exemplo, escala zero); nesse caso o objeto não muda.
    void applyLinear(const Matrix4& transform, const Vector3& pivot);
    // true se o objeto tem alguma rotação, escala ou cisalhamento aplicado.
    bool hasLinear() const { return hasLinear_; }
    const Matrix4& linear() const { return linear_; }

    // Leva um ponto do objeto original (sem nenhuma edição) para onde ele está
    // agora no mundo:  mundo = deslocamento + linear * p.
    Vector3 toWorld(const Vector3& p) const;
    // O contrário: de um ponto do mundo para o ponto do objeto original:
    //     p = linear^-1 * (mundo - deslocamento).
    // A interface guarda o ponto clicado assim, para ele acompanhar o objeto
    // quando o objeto anda, gira, escala ou cisalha.
    Vector3 toLocal(const Vector3& worldPoint) const;

    // Caixa que envolve o objeto onde ele está agora (já com o deslocamento e as
    // transformações). Devolve false se o objeto de dentro não tem caixa.
    bool bounds(Vector3& minimo, Vector3& maximo) const override;

    // ------------------------------------------------------------ cor
    // Pinta o objeto com uma cor lisa (sem textura).
    void setColor(const Color& color);
    // Volta para o material original.
    void resetColor();
    // true se este objeto foi pintado (pela própria interface, não pelo original).
    bool hasOwnColor() const { return paint_ != nullptr; }
    // A cor da pintura (só vale se hasOwnColor()).
    const Color& color() const { return color_; }
    // O material de pintura em uso: o próprio, ou o do original (se for um
    // espelho e não tiver cor própria), ou nullptr (usa o material original).
    const Material* paintMaterial() const;

    // ------------------------------------------------------------ espelho
    // Diz que este objeto é o espelho de original, no plano de normal planeNormal.
    // Dá erro (std::invalid_argument) se original for nullptr, ele mesmo, ou se
    // a normal for nula.
    void followMirror(const EditableObject* original, const Vector3& planeNormal);
    // O original, se este objeto for um espelho; senão nullptr.
    const EditableObject* mirrorOriginal() const { return original_; }

    // O objeto de verdade, que está dentro do embrulho.
    const Object* inner() const { return object_; }

private:
    const Object* object_;
    Vector3 offset_;
    // Rotação, escala e cisalhamento: um ponto p do objeto original vai para
    // totalOffset() + linear_ * p. Sem transformações, linear_ é a identidade.
    Matrix4 linear_;
    Matrix4 linearInverse_;
    Matrix4 linearNormal_;  // (linear_^-1)^T, a matriz das normais
    bool hasLinear_ = false;
    Material* paint_;  // dono; nullptr = sem pintura
    Color color_;
    const EditableObject* original_;  // não é dono; nullptr = não é espelho
    Vector3 planeNormal_;              // unitária
    Vector3 planeShift_;               // quanto o plano do espelho andou
};
