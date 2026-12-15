#include "scene/EditableObject.h"

#include "core/HitRecord.h"
#include "core/Ray.h"

#include <stdexcept>

EditableObject::EditableObject(const Object* object) {
    if (object == nullptr) {
        throw std::invalid_argument("EditableObject: o objeto não pode ser nullptr");
    }
    object_ = object;
    offset_ = Vector3(0.0f, 0.0f, 0.0f);
    paint_ = nullptr;
    color_ = Color(1.0f, 1.0f, 1.0f);
    original_ = nullptr;
    planeNormal_ = Vector3(0.0f, 1.0f, 0.0f);
    planeShift_ = Vector3(0.0f, 0.0f, 0.0f);
}

EditableObject::~EditableObject() {
    delete paint_;
}

// --------------------------------------------------------------------- translação

void EditableObject::move(const Vector3& delta) {
    offset_ = offset_ + delta;
}

void EditableObject::movePlane(const Vector3& delta) {
    planeShift_ = planeShift_ + delta;
}

void EditableObject::resetPosition() {
    offset_ = Vector3(0.0f, 0.0f, 0.0f);
    planeShift_ = Vector3(0.0f, 0.0f, 0.0f);
}

Vector3 EditableObject::totalOffset() const {
    if (original_ == nullptr) {
        return offset_;
    }

    // O espelho de um DESLOCAMENTO d no plano de normal n (unitária):
    //     L(d) = d - 2 (d · n) n
    // (d · n) n é a parte de d que atravessa o plano; o espelho inverte só
    // essa parte e mantém a parte paralela ao plano. É a mesma conta da matriz
    // de reflexão, só que sem a translação (um deslocamento não tem posição).
    // Exemplo: plano z = constante (n = (0, 0, 1)) e d = (1, 0, 2):
    //     L(d) = (1, 0, 2) - 2 * 2 * (0, 0, 1) = (1, 0, -2).
    //
    // Se o plano também andou s, o espelho de um ponto q vira R(q - s) + s
    // (leva o plano de volta ao lugar, reflete e traz de novo). Com o original
    // andando d, o espelho anda:
    //     L(d - s) + s
    // Casos: só o original anda (s = 0)       -> L(d): o espelho anda refletido;
    //        tudo anda junto (d = s)          -> s:    o espelho anda igual.
    const Vector3 d = original_->totalOffset() - planeShift_;
    const Vector3 refletido = d - planeNormal_ * (2.0f * d.dot(planeNormal_));
    return refletido + planeShift_ + offset_;
}

// --------------------------------------------------------------------- cor

void EditableObject::setColor(const Color& color) {
    // Tinta lisa: ka = kd = a cor (a mesma regra do catálogo), um brilho fraco
    // (ks cinza 0,3, m = 30) e sem textura, para a cor nova aparecer bem.
    Material* novo = new Material(color, color, Color(0.3f, 0.3f, 0.3f), 30.0f, nullptr);
    delete paint_;
    paint_ = novo;
    color_ = color;
}

void EditableObject::resetColor() {
    delete paint_;
    paint_ = nullptr;
}

const Material* EditableObject::paintMaterial() const {
    if (paint_ != nullptr) {
        return paint_;
    }
    // Um espelho sem cor própria fica com a cor do original.
    if (original_ != nullptr) {
        return original_->paintMaterial();
    }
    return nullptr;
}

// --------------------------------------------------------------------- espelho

void EditableObject::followMirror(const EditableObject* original, const Vector3& planeNormal) {
    if (original == nullptr || original == this) {
        throw std::invalid_argument("EditableObject: original inválido para o espelho");
    }
    if (planeNormal.length() < 1e-6f) {
        throw std::invalid_argument("EditableObject: a normal do espelho não pode ser nula");
    }
    original_ = original;
    planeNormal_ = planeNormal.normalized();
}

// --------------------------------------------------------------------- interseção

bool EditableObject::intersect(const Ray& ray, float tMin, float tMax, HitRecord& hit) const {
    // Mover o objeto por d é o mesmo que mover o RAIO por -d:
    // o ponto O + t D acerta o objeto movido  <=>  (O - d) + t D acerta o objeto
    // no lugar original. A direção D não muda, então o t também é o mesmo.
    const Vector3 d = totalOffset();
    Ray raioLocal;
    raioLocal.origin = ray.origin - d;
    raioLocal.direction = ray.direction;

    // HitRecord à parte: se não acertar, hit não pode ser alterado (contrato do Object).
    HitRecord local;
    if (!object_->intersect(raioLocal, tMin, tMax, local)) {
        return false;
    }

    // O ponto achado está no lugar original: soma d para levá-lo ao lugar movido.
    // A normal não muda, porque a translação não gira a superfície.
    local.point = local.point + d;

    const Material* tinta = paintMaterial();
    if (tinta != nullptr) {
        local.material = tinta;
    }
    // O objeto atingido passa a ser o embrulho (é ele que a interface seleciona).
    local.object = this;

    hit = local;
    return true;
}
