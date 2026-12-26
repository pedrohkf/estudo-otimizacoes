#include "mundo/cenarios.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

namespace {

// A posição de cada espécie na lista de especiesDaFloresta().
enum IndiceEspecie : size_t { PINHEIRO, OLMO, PEDRA, PEDRA_COM_MUSGO, ARCO, FLORES, CAPIM, GRAVETO, MONTANHA, TOTAL_ESPECIES };

std::vector<Receita> especiesDaFloresta() {
    const std::string pasta = std::string(PASTA_MODELOS) + "/floresta/";
    constexpr auto CIMA = OpcoesModelo::Folhas::CIMA;
    constexpr MedidasAtlas ARVORE{.grade = 8, .foto = 256}, PAISAGEM{.grade = 8, .foto = 512};
    std::vector<Receita> r(TOTAL_ESPECIES);
    // Só 4.660 triângulos: de perto, o 3D sai mais barato que a foto.
    r[PINHEIRO] = {.nome = "pinheiro",
                   .arquivo = pasta + "pinheiro.glb",
                   .opcoes = {.natural = true},
                   .tamanhos = 1.4f,
                   .atlas = ARVORE,
                   .colisao = Colisao::TRONCO};
    // 38 mil triângulos, quase todos em galhinhos.
    r[OLMO] = {.nome = "olmo",
               .arquivo = pasta + "olmo.glb",
               .opcoes = {.natural = true, .tom = {1.1f, 1.15f, 0.95f}, .galhosLonge = 5000},
               .tamanhos = 1.3f,
               .distanciaCompleta = 14,
               .atlas = ARVORE,
               .colisao = Colisao::TRONCO};
    r[PEDRA] = {
        .nome = "pedra", .arquivo = pasta + "pedra.glb", .opcoes = {.natural = true, .tom = {0.8f, 0.8f, 0.8f}}, .colisao = Colisao::MALHA};
    r[PEDRA_COM_MUSGO] = {.nome = "pedra com musgo",
                          .arquivo = pasta + "pedra_musgo.glb",
                          .opcoes = {.natural = true, .tom = {0.55f, 0.5f, 0.6f}},
                          .colisao = Colisao::MALHA};
    r[ARCO] = {.nome = "arco", .arquivo = pasta + "arco.glb", .opcoes = {.natural = true}, .colisao = Colisao::MALHA};
    r[FLORES] = {.nome = "flores",
                 .arquivo = pasta + "flores.glb",
                 .opcoes = {.natural = true, .folhas = CIMA, .recorte = 2.2f, .tom = {0.8f, 0.8f, 0.8f}},
                 .impostor = false,
                 .distancia = 30};
    r[CAPIM] = {.nome = "capim",
                .arquivo = pasta + "capim.glb",
                .opcoes = {.natural = true, .folhas = CIMA, .recorte = 0.32f, .tom = {0.24f, 0.33f, 0.26f}},
                .impostor = false,
                .distancia = 20};
    r[GRAVETO] = {.nome = "graveto",
                  .arquivo = pasta + "graveto.glb",
                  .opcoes = {.natural = true, .folhas = CIMA},
                  .impostor = false,
                  .distancia = 18};
    r[MONTANHA] = {.nome = "montanha",
                   .arquivo = pasta + "montanha.glb",
                   .opcoes = {.natural = true},
                   .tamanhos = 1,
                   .atlas = PAISAGEM,
                   .soFoto = true};
    return r;
}

// Apoiada no chão. afundar: quanto entra na terra, em metros.
Instancia apoiar(const Terreno& t, float x, float z, float escala, float giro, float afundar) {
    return {{x, t.altura(x, z) - afundar, z}, escala, giro, 1};
}

float distanciaDoLago(float x, float z) {
    constexpr float LAGO_X = 45, LAGO_Z = -35;
    return std::hypot(x - LAGO_X, z - LAGO_Z);
}

// Uma trilha que serpenteia do começo até o fundo do vale. A mesma curva está
// em shaders/terreno.frag.
float distanciaDaTrilha(float x, float z) {
    if (z > 12) return std::hypot(x, z - 12);
    return std::abs(x - 7 * std::sin((z - 3) * 0.055f) * std::min(1.0f, (3 - z) / 25));
}

// Manchas de mata fechada e clareiras, de -1 a 1.
float densidadeDaMata(float x, float z) {
    return std::sin(x * 0.061f + 1.3f) * std::cos(z * 0.053f - 0.4f) * 0.6f + std::sin((x + z) * 0.031f) * 0.4f;
}

class Plantador {
public:
    explicit Plantador(const Terreno& t) : terreno(t), receitas(especiesDaFloresta()) {}

    std::vector<Receita> plantar() {
        plantarPinheiros();
        plantarMudas();
        espalharPedras();
        plantarRasteiras();
        espalharGravetos();
        embaralhar();
        // O que este cenário não usa (olmo, arco e montanha) nem é carregado.
        std::erase_if(receitas, [](const Receita& e) { return e.lugares.empty(); });
        return std::move(receitas);
    }

private:
    const Terreno& terreno;
    std::vector<Receita> receitas;
    uint32_t semente = 20261224;

    float sortear() { // xorshift, de 0 a 1: sempre a mesma floresta
        semente ^= semente << 13;
        semente ^= semente >> 17;
        semente ^= semente << 5;
        return static_cast<float>(semente & 0xffffffu) / 16777216.0f;
    }
    float sortear(float a, float b) { return a + (b - a) * sortear(); }

    // Percorre o vale em uma grade torta: espalhado, mas sem amontoar.
    template <class Funcao>
    void espalhar(float passo, Funcao&& funcao) {
        for (float z = -160; z < 62; z += passo)
            for (float x = -108; x < 108; x += passo) {
                // Em linhas separadas: como argumentos, a ordem dos dois
                // sorteios mudaria de um compilador para outro.
                const float dz = sortear(0, passo);
                const float dx = sortear(0, passo);
                funcao(x + dx, z + dz);
            }
    }

    void por(IndiceEspecie especie, float x, float z, float escala, float afundar) {
        receitas[especie].lugares.push_back(apoiar(terreno, x, z, escala, sortear(0, glm::two_pi<float>()), afundar));
    }

    float planura(float x, float z) const { // 1 = chão reto
        return terreno.normal(static_cast<int>(std::round(x - Terreno::ORIGEM_X)), static_cast<int>(std::round(z - Terreno::ORIGEM_Z))).y;
    }
    // Longe da trilha, do lago e de onde o personagem começa.
    static bool livre(float x, float z, float folga) {
        return distanciaDaTrilha(x, z) > folga && std::hypot(x, z - 3) > folga + 1.5f && distanciaDoLago(x, z) > 22;
    }

    // Altos e bem juntos: a mata fechada.
    void plantarPinheiros() {
        espalhar(4.9f, [&](float x, float z) {
            const float plano = planura(x, z);
            if (!livre(x, z, 2.6f) || plano < 0.80f || sortear() > 0.72f + 0.25f * densidadeDaMata(x, z)) return;
            // Na ladeira, o pé largo do tronco precisa entrar mais na terra.
            const float escala = sortear(0.42f, 0.80f);
            por(PINHEIRO, x, z, escala, 0.2f + 2.2f * escala * std::sqrt(1 - plano * plano) / plano);
        });
    }

    // Pinheiros novos, que fecham a vista na altura dos olhos.
    void plantarMudas() {
        constexpr float ALTURA_PINHEIRO = 41, TRONCO_SEM_COPA = 0.40f;
        espalhar(5.5f, [&](float x, float z) {
            if (!livre(x, z, 2.2f) || planura(x, z) <= 0.8f || sortear() >= 0.5f) return;
            const float escala = sortear(0.05f, 0.18f);
            por(PINHEIRO, x, z, escala, ALTURA_PINHEIRO * escala * TRONCO_SEM_COPA); // enterra o tronco: a copa começa no chão
        });
    }

    // Também na beira da trilha.
    void espalharPedras() {
        espalhar(7.0f, [&](float x, float z) {
            if (!livre(x, z, 1.7f) || planura(x, z) < 0.7f || sortear() > 0.45f) return;
            if (sortear() < 0.45f) {
                const float escala = sortear(0.3f, 1.1f);
                por(PEDRA, x, z, escala, 0.6f * escala);
            } else {
                const float escala = sortear(1.0f, 4.5f);
                por(PEDRA_COM_MUSGO, x, z, escala, 0.08f * escala);
            }
        });
    }

    // Mais capim perto da trilha e nas clareiras, onde bate sol.
    void plantarRasteiras() {
        espalhar(1.7f, [&](float x, float z) {
            if (planura(x, z) < 0.85f || distanciaDoLago(x, z) < 20 || distanciaDaTrilha(x, z) < 1.3f) return;
            const float sol = distanciaDaTrilha(x, z) < 6 ? 0.25f : 0.0f;
            const float chanceDeCapim = 0.62f - 0.25f * densidadeDaMata(x, z) + sol;
            if (sortear() < chanceDeCapim) por(CAPIM, x, z, sortear(0.55f, 1.15f), 0.05f);
            else if (sortear() < 0.05f + 0.3f * sol) por(FLORES, x, z, sortear(0.35f, 0.65f), 0.1f);
        });
    }

    void espalharGravetos() {
        espalhar(6.0f, [&](float x, float z) {
            if (planura(x, z) > 0.88f && distanciaDoLago(x, z) > 24 && sortear() < 0.6f) por(GRAVETO, x, z, sortear(1.0f, 4.0f), -0.01f);
        });
    }

    // Assim, ao diminuir a quantidade, a floresta fica rala por igual.
    void embaralhar() {
        for (Receita& e : receitas)
            for (size_t k = e.lugares.size(); k > 1; --k)
                std::swap(e.lugares[k - 1], e.lugares[static_cast<size_t>(sortear() * static_cast<float>(k))]);
    }
};

} // namespace

// Posições em meio círculo à frente da câmera, das mais próximas para as mais
// distantes. Assim, aumentar a quantidade só acrescenta objetos no fundo.
std::vector<Receita> criarCadeiras(const Terreno& terreno, const std::string& arquivo) {
    constexpr int RAIO = 90, MAXIMO = 10000;
    constexpr float ESPACO = 1.2f; // metros entre uma cadeira e outra
    std::vector<Instancia> lugares;
    for (int z = 0; z <= RAIO; ++z)
        for (int x = -RAIO; x <= RAIO; ++x) {
            const float giro = glm::radians(static_cast<float>((x * 73 + z * 151) % 360));
            lugares.push_back(apoiar(terreno, static_cast<float>(x) * ESPACO, static_cast<float>(-z) * ESPACO, 1, giro, 0));
        }
    const auto distancia2 = [](const Instancia& i) { return i.lugar.x * i.lugar.x + i.lugar.z * i.lugar.z; };
    std::stable_sort(lugares.begin(), lugares.end(), [&](const Instancia& a, const Instancia& b) { return distancia2(a) < distancia2(b); });
    lugares.resize(MAXIMO);
    return {{.nome = "cadeira", .arquivo = arquivo, .distancia = ALCANCE_CADEIRA, .lugares = std::move(lugares)}};
}

std::vector<Receita> criarFloresta(const Terreno& terreno) {
    return Plantador(terreno).plantar();
}

std::vector<Receita> criarVitrine(const Terreno& terreno) {
    std::vector<Receita> receitas = especiesDaFloresta();
    const auto por = [&](IndiceEspecie especie, float x, float z, float escala) {
        receitas[especie].lugares.push_back(apoiar(terreno, x, z, escala, 0, 0));
    };
    por(PINHEIRO, -13, -14, 0.3f);
    por(OLMO, -3, -14, 0.45f);
    por(PEDRA, 5, -8, 0.8f);
    por(PEDRA_COM_MUSGO, 8.5f, -6, 2);
    por(ARCO, 14, -12, 6);
    por(FLORES, -7.5f, -5, 0.8f);
    por(CAPIM, 1.5f, -3, 1.2f);
    por(GRAVETO, 3, -1.5f, 2);
    por(MONTANHA, 60, -300, 0.6f);
    return receitas;
}
