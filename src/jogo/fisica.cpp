#include "jogo/fisica.hpp"

// O Jolt.h precisa vir antes dos outros da Jolt.
#include <Jolt/Jolt.h>

#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Character/CharacterVirtual.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayerInterfaceTable.h>
#include <Jolt/Physics/Collision/BroadPhase/ObjectVsBroadPhaseLayerFilterTable.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/ObjectLayerPairFilterTable.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/HeightFieldShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/ScaledShape.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/RegisterTypes.h>

#include <algorithm>
#include <stdexcept>
#include <string>

#include "mundo/personagem.hpp"

namespace {

// Camadas: o que é fixo não precisa ser testado contra o que é fixo.
constexpr JPH::ObjectLayer FIXO = 0, MOVEL = 1, TRONCO = 2;
constexpr JPH::BroadPhaseLayer GRUPO_FIXO(0), GRUPO_MOVEL(1);

JPH::Vec3 jolt(glm::vec3 v) {
    return {v.x, v.y, v.z};
}
glm::vec3 nosso(JPH::Vec3 v) {
    return {v.GetX(), v.GetY(), v.GetZ()};
}

// A Jolt precisa ser iniciada uma única vez no programa.
struct Biblioteca {
    Biblioteca() {
        JPH::RegisterDefaultAllocator();
        JPH::Factory::sInstance = new JPH::Factory;
        JPH::RegisterTypes();
    }
    ~Biblioteca() {
        JPH::UnregisterTypes();
        delete JPH::Factory::sInstance;
        JPH::Factory::sInstance = nullptr;
    }
};

glm::vec2 aproximar(glm::vec2 atual, glm::vec2 alvo, float maximo) {
    const glm::vec2 d = alvo - atual;
    const float n = glm::length(d);
    return n <= maximo ? alvo : atual + d / n * maximo;
}

} // namespace

struct Fisica::Interno {
    JPH::BroadPhaseLayerInterfaceTable grupos{3, 2};
    JPH::ObjectLayerPairFilterTable pares{3};
    std::unique_ptr<JPH::ObjectVsBroadPhaseLayerFilterTable> filtro;
    JPH::TempAllocatorImpl memoria{4 * 1024 * 1024};
    JPH::PhysicsSystem mundo;
    JPH::Ref<JPH::CharacterVirtual> corpo;
    std::vector<JPH::ShapeRefC> formas;
    std::vector<JPH::BodyID> obstaculos;

    glm::vec3 anterior{0}, atual{0}, inicio{0};
    glm::vec2 plano{0}; // velocidade horizontal
    float sobra = 0;
    bool querPular = false;

    void passo(const Comando& c);
};

Fisica::Fisica(const Terreno& terreno, glm::vec2 inicio) {
    static const Biblioteca biblioteca;
    interno = std::make_unique<Interno>();
    interno->grupos.MapObjectToBroadPhaseLayer(FIXO, GRUPO_FIXO);
    interno->grupos.MapObjectToBroadPhaseLayer(MOVEL, GRUPO_MOVEL);
    interno->grupos.MapObjectToBroadPhaseLayer(TRONCO, GRUPO_FIXO);
    interno->pares.EnableCollision(FIXO, MOVEL);
    interno->pares.EnableCollision(TRONCO, MOVEL);
    interno->pares.EnableCollision(MOVEL, MOVEL);
    interno->filtro = std::make_unique<JPH::ObjectVsBroadPhaseLayerFilterTable>(interno->grupos, 2, interno->pares, 3);
    interno->mundo.Init(16384, 0, 1024, 1024, interno->grupos, *interno->filtro, interno->pares);
    interno->mundo.SetGravity({0, -GRAVIDADE, 0});

    const JPH::HeightFieldShapeSettings relevo(terreno.alturas.data(), {Terreno::ORIGEM_X, 0, Terreno::ORIGEM_Z}, JPH::Vec3::sOne(),
                                               Terreno::LADO);
    const JPH::ShapeSettings::ShapeResult forma = relevo.Create();
    if (forma.HasError()) throw std::runtime_error(std::string("terreno da fisica: ") + forma.GetError().c_str());
    interno->mundo.GetBodyInterface().CreateAndAddBody(
        {forma.Get(), JPH::RVec3::sZero(), JPH::Quat::sIdentity(), JPH::EMotionType::Static, FIXO}, JPH::EActivation::DontActivate);
    interno->mundo.OptimizeBroadPhase();

    // Cápsula com a origem nos pés: não engancha em quinas como uma caixa.
    JPH::Ref<JPH::CharacterVirtualSettings> s = new JPH::CharacterVirtualSettings;
    s->mShape = new JPH::RotatedTranslatedShape({0, personagem::ALTURA / 2, 0}, JPH::Quat::sIdentity(),
                                                new JPH::CapsuleShape(personagem::ALTURA / 2 - personagem::RAIO, personagem::RAIO));
    s->mSupportingVolume = JPH::Plane(JPH::Vec3::sAxisY(), -personagem::RAIO); // só apoia pela parte de baixo
    s->mMaxSlopeAngle = JPH::DegreesToRadians(LADEIRA);
    interno->inicio = interno->atual = interno->anterior = {inicio.x, terreno.altura(inicio.x, inicio.y) + 0.05f, inicio.y};
    interno->corpo = new JPH::CharacterVirtual(s, jolt(interno->inicio), JPH::Quat::sIdentity(), 0, &interno->mundo);
}

Fisica::~Fisica() = default;

int Fisica::novaForma(const std::vector<glm::vec3>& pontos, const std::vector<uint32_t>& indices) {
    JPH::VertexList v;
    JPH::IndexedTriangleList t;
    for (const glm::vec3& p : pontos) v.push_back({p.x, p.y, p.z});
    for (size_t k = 0; k + 2 < indices.size(); k += 3) t.push_back({indices[k], indices[k + 1], indices[k + 2], 0});
    const JPH::ShapeSettings::ShapeResult r = JPH::MeshShapeSettings(std::move(v), std::move(t)).Create();
    if (r.HasError()) throw std::runtime_error(std::string("forma da fisica: ") + r.GetError().c_str());
    interno->formas.push_back(r.Get());
    return static_cast<int>(interno->formas.size()) - 1;
}

void Fisica::fixar(int forma, glm::vec3 lugar, float giro, float escala) {
    const JPH::ShapeRefC f = new JPH::ScaledShape(interno->formas[static_cast<size_t>(forma)], JPH::Vec3::sReplicate(escala));
    interno->obstaculos.push_back(interno->mundo.GetBodyInterface().CreateAndAddBody(
        {f, jolt(lugar), JPH::Quat::sRotation(JPH::Vec3::sAxisY(), giro), JPH::EMotionType::Static, FIXO}, JPH::EActivation::DontActivate));
}

void Fisica::fixarTronco(glm::vec3 base, float raio, float altura) {
    interno->obstaculos.push_back(interno->mundo.GetBodyInterface().CreateAndAddBody(
        {new JPH::CylinderShape(altura / 2, raio, std::min(0.05f, raio * 0.5f)), jolt(base + glm::vec3(0, altura / 2, 0)),
         JPH::Quat::sIdentity(), JPH::EMotionType::Static, TRONCO},
        JPH::EActivation::DontActivate));
}

void Fisica::limpar() {
    JPH::BodyInterface& b = interno->mundo.GetBodyInterface();
    for (const JPH::BodyID& id : interno->obstaculos) {
        b.RemoveBody(id);
        b.DestroyBody(id);
    }
    interno->obstaculos.clear();
}

void Fisica::prontos() {
    interno->mundo.OptimizeBroadPhase();
}

void Fisica::Interno::passo(const Comando& c) {
    using Estado = JPH::CharacterVirtual::EGroundState;
    const Estado estado = corpo->GetGroundState();
    const bool noChao = estado == Estado::OnGround;
    const float subindo = corpo->GetLinearVelocity().GetY();

    // No chão responde na hora; no ar, só corrige um pouco a direção.
    const glm::vec2 alvo = c.direcao * (c.correr ? CORRER : ANDAR);
    plano = aproximar(plano, alvo, (noChao ? 40.0f : 8.0f) * PASSO);

    float vertical = subindo;
    if (noChao && subindo < 0.1f) {
        vertical = querPular ? PULO : 0.0f;
        querPular = false;
    } else if (estado == Estado::OnSteepGround) {
        // Escorregando: parte da queda vira deslize, então vale a velocidade real.
        vertical = std::max(subindo, (atual.y - anterior.y) / PASSO);
    }
    vertical = std::max(vertical - GRAVIDADE * PASSO, -40.0f);

    JPH::Vec3 v(plano.x, 0, plano.y);
    if (estado == Estado::OnSteepGround) v = corpo->CancelVelocityTowardsSteepSlopes(v);
    corpo->SetLinearVelocity(v + JPH::Vec3(0, vertical, 0));

    // Além de mover, gruda no chão ao descer e sobe degraus baixos.
    const JPH::CharacterVirtual::ExtendedUpdateSettings ajustes;
    corpo->ExtendedUpdate(PASSO, mundo.GetGravity(), ajustes, mundo.GetDefaultBroadPhaseLayerFilter(MOVEL),
                          mundo.GetDefaultLayerFilter(MOVEL), {}, {}, memoria);

    anterior = atual;
    atual = nosso(corpo->GetPosition());
    if (atual.y < -60) { // caiu para fora do mundo
        corpo->SetPosition(jolt(inicio));
        corpo->SetLinearVelocity(JPH::Vec3::sZero());
        atual = anterior = inicio;
    }
}

void Fisica::avancar(float dt, const Comando& c) {
    interno->querPular = interno->querPular || (c.pular && apoio() == Apoio::CHAO);
    interno->sobra = std::min(interno->sobra + dt, 0.25f); // depois de uma travada, não tenta recuperar tudo
    for (; interno->sobra >= PASSO; interno->sobra -= PASSO) interno->passo(c);
}

glm::vec3 Fisica::pes() const {
    return glm::mix(interno->anterior, interno->atual, interno->sobra / PASSO);
}
glm::vec3 Fisica::velocidade() const {
    return (interno->atual - interno->anterior) / PASSO;
}

Fisica::Apoio Fisica::apoio() const {
    using Estado = JPH::CharacterVirtual::EGroundState;
    const Estado e = interno->corpo->GetGroundState();
    return e == Estado::OnGround ? Apoio::CHAO : e == Estado::OnSteepGround ? Apoio::LADEIRA : Apoio::AR;
}

float Fisica::distanciaLivre(glm::vec3 origem, glm::vec3 direcao, float maximo) const {
    JPH::RayCastResult r;
    const JPH::RRayCast raio(jolt(origem), jolt(direcao * maximo));
    return interno->mundo.GetNarrowPhaseQuery().CastRay(raio, r, JPH::BroadPhaseLayerFilter(),
                                                        JPH::DefaultObjectLayerFilter(interno->pares, MOVEL))
               ? r.mFraction * maximo
               : maximo;
}
