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
    linear_ = Matrix4::identity();
    linearInverse_ = Matrix4::identity();
    linearNormal_ = Matrix4::identity();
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
    linear_ = Matrix4::identity();
    linearInverse_ = Matrix4::identity();
    linearNormal_ = Matrix4::identity();
    hasLinear_ = false;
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

// --------------------------------------------------------------------- rotação, escala, cisalhamento

void EditableObject::applyLinear(const Matrix4& transform, const Vector3& pivot) {
    // A transformação é pedida no mundo, em torno do pivot:
    //     mundo = T(pivot) * transform * T(-pivot)
    // O ponto original p está agora em f(p) = d + linear_ * p (d = deslocamento).
    // Depois da transformação ele vai para mundo * f(p) = mundo * T(d) * linear_ * p.
    // Como guardamos o deslocamento d à parte, o novo linear_ é
    //     T(-d) * mundo * T(d) * linear_
    const Vector3 d = totalOffset();
    const Matrix4 mundo = Matrix4::translation(pivot) * transform * Matrix4::translation(pivot * -1.0f);
    const Matrix4 novo =
        Matrix4::translation(d * -1.0f) * mundo * Matrix4::translation(d) * linear_;
    // A inversa pode falhar (matriz singular): calculamos antes de mexer em qualquer campo.
    const Matrix4 inversa = novo.inverse();
    linear_ = novo;
    linearInverse_ = inversa;
    linearNormal_ = inversa.transposed();
    hasLinear_ = true;
}

Vector3 EditableObject::toWorld(const Vector3& p) const {
    Vector3 q = p;
    if (hasLinear_) {
        q = linear_.transformPoint(p);
    }
    return q + totalOffset();
}

Vector3 EditableObject::toLocal(const Vector3& worldPoint) const {
    // Desfaz na ordem contrária: primeiro tira o deslocamento, depois a matriz.
    Vector3 q = worldPoint - totalOffset();
    if (hasLinear_) {
        q = linearInverse_.transformPoint(q);
    }
    return q;
}

bool EditableObject::bounds(Vector3& minimo, Vector3& maximo) const {
    if (!object_->bounds(minimo, maximo)) {
        return false;
    }
    if (hasLinear_) {
        linear_.transformBox(minimo, maximo);
    }
    const Vector3 d = totalOffset();
    minimo = minimo + d;
    maximo = maximo + d;
    return true;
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
    if (hasLinear_) {
        // Com rotação, escala ou cisalhamento, o raio volta ao espaço do objeto pela
        // matriz inversa (a direção não é normalizada, então o t continua o mesmo).
        raioLocal.origin = linearInverse_.transformPoint(raioLocal.origin);
        raioLocal.direction = linearInverse_.transformVector(ray.direction);
    }

    // HitRecord à parte: se não acertar, hit não pode ser alterado (contrato do Object).
    HitRecord local;
    if (!object_->intersect(raioLocal, tMin, tMax, local)) {
        return false;
    }

    // O ponto achado está no lugar original: soma d para levá-lo ao lugar movido.
    // A normal não muda, porque a translação não gira a superfície.
    if (hasLinear_) {
        local.point = ray.at(local.t);
        // As normais se transformam pela inversa transposta: (M^-1)^T.
        local.normal = linearNormal_.transformVector(local.normal).normalized();
    } else {
        local.point = local.point + d;
    }

    const Material* tinta = paintMaterial();
    if (tinta != nullptr) {
        local.material = tinta;
    }
    // O objeto atingido passa a ser o embrulho (é ele que a interface seleciona).
    local.object = this;

    hit = local;
    return true;
}
