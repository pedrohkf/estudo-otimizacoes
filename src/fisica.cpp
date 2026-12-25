#include <Jolt/Jolt.h>
// O Jolt.h precisa vir antes dos outros.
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
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include "fisica.hpp"

namespace {

// Camadas: o que é fixo não precisa ser testado contra o que é fixo.
constexpr JPH::ObjectLayer FIXO = 0, MOVEL = 1, TRONCO = 2;
constexpr JPH::BroadPhaseLayer GRUPO_FIXO(0), GRUPO_MOVEL(1);

JPH::Vec3 jolt(glm::vec3 v) { return {v.x, v.y, v.z}; }
glm::vec3 nosso(JPH::Vec3 v) { return {v.GetX(), v.GetY(), v.GetZ()}; }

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
    i = std::make_unique<Interno>();
    i->grupos.MapObjectToBroadPhaseLayer(FIXO, GRUPO_FIXO);
    i->grupos.MapObjectToBroadPhaseLayer(MOVEL, GRUPO_MOVEL);
    i->grupos.MapObjectToBroadPhaseLayer(TRONCO, GRUPO_FIXO);
    i->pares.EnableCollision(FIXO, MOVEL);
    i->pares.EnableCollision(TRONCO, MOVEL);
    i->pares.EnableCollision(MOVEL, MOVEL);
    i->filtro = std::make_unique<JPH::ObjectVsBroadPhaseLayerFilterTable>(i->grupos, 2, i->pares, 3);
    i->mundo.Init(16384, 0, 1024, 1024, i->grupos, *i->filtro, i->pares);
    i->mundo.SetGravity({0, -GRAVIDADE, 0});

    const JPH::HeightFieldShapeSettings relevo(terreno.alturas.data(), {Terreno::ORIGEM_X, 0, Terreno::ORIGEM_Z}, JPH::Vec3::sOne(), Terreno::LADO);
    const JPH::ShapeSettings::ShapeResult forma = relevo.Create();
    if (forma.HasError()) throw std::runtime_error(std::string("terreno da fisica: ") + forma.GetError().c_str());
    i->mundo.GetBodyInterface().CreateAndAddBody({forma.Get(), JPH::RVec3::sZero(), JPH::Quat::sIdentity(), JPH::EMotionType::Static, FIXO}, JPH::EActivation::DontActivate);
    i->mundo.OptimizeBroadPhase();

    // Cápsula com a origem nos pés: não engancha em quinas como uma caixa.
    JPH::Ref<JPH::CharacterVirtualSettings> s = new JPH::CharacterVirtualSettings;
    s->mShape = new JPH::RotatedTranslatedShape({0, ALTURA / 2, 0}, JPH::Quat::sIdentity(), new JPH::CapsuleShape(ALTURA / 2 - RAIO, RAIO));
    s->mSupportingVolume = JPH::Plane(JPH::Vec3::sAxisY(), -RAIO); // só apoia pela parte de baixo
    s->mMaxSlopeAngle = JPH::DegreesToRadians(LADEIRA);
    i->inicio = i->atual = i->anterior = {inicio.x, terreno.altura(inicio.x, inicio.y) + 0.05f, inicio.y};
    i->corpo = new JPH::CharacterVirtual(s, jolt(i->inicio), JPH::Quat::sIdentity(), 0, &i->mundo);
}

Fisica::~Fisica() = default;

int Fisica::novaForma(const std::vector<glm::vec3>& pontos, const std::vector<uint32_t>& indices) {
    JPH::VertexList v;
    JPH::IndexedTriangleList t;
    for (const glm::vec3& p : pontos) v.push_back({p.x, p.y, p.z});
    for (size_t k = 0; k + 2 < indices.size(); k += 3) t.push_back({indices[k], indices[k + 1], indices[k + 2], 0});
    const JPH::ShapeSettings::ShapeResult r = JPH::MeshShapeSettings(std::move(v), std::move(t)).Create();
    if (r.HasError()) throw std::runtime_error(std::string("forma da fisica: ") + r.GetError().c_str());
    i->formas.push_back(r.Get());
    return static_cast<int>(i->formas.size()) - 1;
}

void Fisica::fixar(int forma, glm::vec3 lugar, float giro, float escala) {
    const JPH::ShapeRefC f = new JPH::ScaledShape(i->formas[static_cast<size_t>(forma)], JPH::Vec3::sReplicate(escala));
    i->obstaculos.push_back(i->mundo.GetBodyInterface().CreateAndAddBody({f, jolt(lugar), JPH::Quat::sRotation(JPH::Vec3::sAxisY(), giro), JPH::EMotionType::Static, FIXO}, JPH::EActivation::DontActivate));
}

void Fisica::fixarTronco(glm::vec3 base, float raio, float altura) {
    i->obstaculos.push_back(i->mundo.GetBodyInterface().CreateAndAddBody({new JPH::CylinderShape(altura / 2, raio, std::min(0.05f, raio * 0.5f)), jolt(base + glm::vec3(0, altura / 2, 0)), JPH::Quat::sIdentity(), JPH::EMotionType::Static, TRONCO}, JPH::EActivation::DontActivate));
}

void Fisica::limpar() {
    JPH::BodyInterface& b = i->mundo.GetBodyInterface();
    for (const JPH::BodyID& id : i->obstaculos) {
        b.RemoveBody(id);
        b.DestroyBody(id);
    }
    i->obstaculos.clear();
}

void Fisica::prontos() { i->mundo.OptimizeBroadPhase(); }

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
    corpo->ExtendedUpdate(PASSO, mundo.GetGravity(), ajustes, mundo.GetDefaultBroadPhaseLayerFilter(MOVEL), mundo.GetDefaultLayerFilter(MOVEL), {}, {}, memoria);

    anterior = atual;
    atual = nosso(corpo->GetPosition());
    if (atual.y < -60) { // caiu para fora do mundo
        corpo->SetPosition(jolt(inicio));
        corpo->SetLinearVelocity(JPH::Vec3::sZero());
        atual = anterior = inicio;
    }
}

void Fisica::avancar(float dt, const Comando& c) {
    i->querPular = i->querPular || (c.pular && apoio() == Apoio::CHAO);
    i->sobra = std::min(i->sobra + dt, 0.25f); // depois de uma travada, não tenta recuperar tudo
    for (; i->sobra >= PASSO; i->sobra -= PASSO) i->passo(c);
}

glm::vec3 Fisica::pes() const { return glm::mix(i->anterior, i->atual, i->sobra / PASSO); }
glm::vec3 Fisica::velocidade() const { return (i->atual - i->anterior) / PASSO; }

Fisica::Apoio Fisica::apoio() const {
    using Estado = JPH::CharacterVirtual::EGroundState;
    const Estado e = i->corpo->GetGroundState();
    return e == Estado::OnGround ? Apoio::CHAO : e == Estado::OnSteepGround ? Apoio::LADEIRA : Apoio::AR;
}

float Fisica::distanciaLivre(glm::vec3 origem, glm::vec3 direcao, float maximo) const {
    JPH::RayCastResult r;
    const JPH::RRayCast raio(jolt(origem), jolt(direcao * maximo));
    return i->mundo.GetNarrowPhaseQuery().CastRay(raio, r, JPH::BroadPhaseLayerFilter(), JPH::DefaultObjectLayerFilter(i->pares, MOVEL)) ? r.mFraction * maximo : maximo;
}

int testarFisica() {
    int falhas = 0;
    const auto conferir = [&](bool ok, const char* nome, const char* unidade, double valor) {
        std::printf("%s  %-52s %.3f %s\n", ok ? "ok   " : "FALHA", nome, valor, unidade);
        falhas += !ok;
    };
    const Terreno vale(false), reto(true);
    const auto simular = [](Fisica& f, float segundos, const Comando& c) {
        for (int n = static_cast<int>(std::round(segundos * 60)); n > 0; --n) f.avancar(Fisica::PASSO * 1.0001f, c);
    };

    { // O terreno da física é o mesmo da tela?
        const Fisica f(vale, {0, 3});
        float pior = 0;
        for (int n = 0; n < 5000; ++n) {
            const float x = -120 + static_cast<float>(n * 73 % 2400) * 0.1f + 0.03f, z = -170 + static_cast<float>(n * 151 % 2400) * 0.1f + 0.07f;
            pior = std::max(pior, std::abs(100 - f.distanciaLivre({x, 100, z}, {0, -1, 0}, 200) - vale.altura(x, z)));
        }
        conferir(pior < 0.05f, "maior diferenca entre fisica e desenho", "m", pior);
    }
    {
        Fisica f(vale, {0, 3});
        const glm::vec3 antes = f.pes();
        simular(f, 5, {});
        conferir(f.apoio() == Fisica::Apoio::CHAO && glm::distance(antes, f.pes()) < 0.1f, "parado, nao escorrega", "m", glm::distance(antes, f.pes()));
    }
    for (const bool correr : {false, true}) {
        Fisica f(reto, {0, 3});
        simular(f, 1, {{0, -1}, correr, false});
        const float z = f.pes().z;
        simular(f, 2, {{0, -1}, correr, false});
        const float v = (z - f.pes().z) / 2;
        conferir(std::abs(v - (correr ? Fisica::CORRER : Fisica::ANDAR)) < 0.05f, correr ? "velocidade correndo" : "velocidade andando", "m/s", v);
    }
    { // Pular: altura certa, e segurar o botão no ar não pula de novo.
        Fisica f(reto, {0, 3});
        simular(f, 0.5f, {});
        const float chao = f.pes().y;
        float topo = 0;
        f.avancar(Fisica::PASSO * 1.0001f, {{0, 0}, false, true});
        for (int n = 0; n < 30; ++n) {
            f.avancar(Fisica::PASSO * 1.0001f, {{0, 0}, false, true});
            topo = std::max(topo, f.pes().y - chao);
        }
        conferir(std::abs(topo - Fisica::PULO * Fisica::PULO / (2 * Fisica::GRAVIDADE)) < 0.12f, "altura do pulo", "m", topo);
        simular(f, 2, {});
        conferir(f.apoio() == Fisica::Apoio::CHAO && std::abs(f.pes().y - chao) < 0.03f, "volta ao chao depois do pulo", "m", f.pes().y - chao);
    }
    { // A mesma corrida a 25 e a 240 FPS termina no mesmo lugar?
        glm::vec3 fim[2];
        int k = 0;
        for (const int fps : {25, 240}) {
            Fisica f(vale, {0, 3});
            for (int n = 0; n < fps * 6; ++n) f.avancar(1.0f / static_cast<float>(fps), {{0.6f, -0.8f}, true, false});
            fim[k++] = f.pes();
        }
        conferir(glm::distance(fim[0], fim[1]) < 0.2f, "diferenca entre jogar a 25 e a 240 FPS", "m", glm::distance(fim[0], fim[1]));
    }
    { // Correr contra as montanhas em 16 direções: ninguém sai do vale.
        float maisLonge = 0;
        for (int n = 0; n < 16; ++n) {
            const float a = glm::radians(22.5f * static_cast<float>(n));
            Fisica f(vale, {0, -50});
            simular(f, 45, {{std::cos(a), std::sin(a)}, true, n % 2 == 1});
            maisLonge = std::max({maisLonge, std::abs(f.pes().x), std::abs(f.pes().z + 50)});
        }
        conferir(maisLonge < 125, "mais longe que deu para chegar (borda em 127.5)", "m", maisLonge);
    }
    { // Dois minutos correndo e pulando em zigue-zague pelos morros.
        Fisica f(vale, {0, 3});
        float fundo = 0, alto = 0;
        int ar = 0, ladeira = 0;
        constexpr int total = 7200;
        for (int n = 0; n < total; ++n) {
            const float a = static_cast<float>(n / 180) * 2.4f;
            f.avancar(Fisica::PASSO * 1.0001f, {{std::cos(a), std::sin(a)}, true, n % 200 == 0});
            const float d = f.pes().y - vale.altura(f.pes().x, f.pes().z);
            fundo = std::min(fundo, d);
            alto = std::max(alto, d);
            ar += f.apoio() == Fisica::Apoio::AR;
            ladeira += f.apoio() == Fisica::Apoio::LADEIRA;
        }
        conferir(fundo > -0.1f, "maximo que afundou no chao", "m", -fundo);
        conferir(alto < 4, "maximo que ficou acima do chao", "m", alto);
        std::printf("       (no ar %.0f%% do tempo, escorregando %.0f%%)\n", 100.0 * ar / total, 100.0 * ladeira / total);
    }
    { // Correr contra um tronco: para na casca, sem atravessar.
        Fisica f(reto, {0, 3});
        f.fixarTronco({0, -0.5f, -2}, 0.4f, 4);
        f.prontos();
        simular(f, 3, {{0, -1}, true, false});
        conferir(std::abs(f.pes().z - (-2 + 0.4f + Fisica::RAIO)) < 0.06f, "parou na casca do tronco (z esperado -1.3)", "m", f.pes().z);
    }
    { // Uma pirâmide de malha, girada e ampliada 2x: barra o caminho de quem corre.
        Fisica f(reto, {0, 3});
        const int forma = f.novaForma({{-1, 0, -1}, {1, 0, -1}, {1, 0, 1}, {-1, 0, 1}, {0, 4, 0}}, {0, 4, 1, 1, 4, 2, 2, 4, 3, 3, 4, 0});
        f.fixar(forma, {0, 0, -4}, 0.3f, 2);
        f.prontos();
        float entrou = 0; // quanto passou da parede para dentro; pode contornar, mas não atravessar
        for (int n = 0; n < 180; ++n) {
            f.avancar(Fisica::PASSO * 1.0001f, {{0, -1}, true, false});
            const glm::vec3 d = f.pes() - glm::vec3(0, 0, -4);
            const float x = std::cos(0.3f) * d.x - std::sin(0.3f) * d.z, z = std::sin(0.3f) * d.x + std::cos(0.3f) * d.z;
            entrou = std::max(entrou, 2 * (1 - d.y / 8) - std::max(std::abs(x), std::abs(z)));
        }
        conferir(entrou < 0.02f && std::abs(f.pes().x) > 1, "contornou a pedra girada sem entrar nela", "m", entrou);
    }
    { // Solto em cima da montanha, precisa escorregar para baixo.
        Fisica f(vale, {113, -50});
        const float antes = f.pes().y;
        simular(f, 6, {});
        conferir(f.pes().y < antes - 3, "desceu escorregando da montanha", "m", antes - f.pes().y);
    }
    std::printf(falhas ? "%d verificacoes falharam\n" : "tudo certo\n", falhas);
    return falhas;
}
