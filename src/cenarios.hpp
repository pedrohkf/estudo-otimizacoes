#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include "especie.hpp"
#include "terreno.hpp"

// O que existe em cada cenário e onde fica cada coisa.
constexpr float ESPACO = 1.2f; // metros entre uma cadeira e outra
constexpr int MAX_CADEIRAS = 10000;

enum class Cenario { FLORESTA, CADEIRAS, VITRINE };

// Posições em meio círculo à frente da câmera, das mais próximas para as mais
// distantes. Assim, aumentar a quantidade só acrescenta objetos no fundo.
inline std::vector<Receita> cadeiras(const Terreno& t, const std::string& arquivo) {
    constexpr int raio = 90;
    std::vector<Instancia> p;
    for (int z = 0; z <= raio; ++z)
        for (int x = -raio; x <= raio; ++x) {
            const float px = static_cast<float>(x) * ESPACO, pz = static_cast<float>(-z) * ESPACO;
            p.push_back({{px, t.altura(px, pz), pz}, 1.0f, glm::radians(static_cast<float>((x * 73 + z * 151) % 360)), 1.0f});
        }
    std::stable_sort(p.begin(), p.end(), [](auto& a, auto& b) { return a.lugar.x * a.lugar.x + a.lugar.z * a.lugar.z < b.lugar.x * b.lugar.x + b.lugar.z * b.lugar.z; });
    p.resize(MAX_CADEIRAS);
    return {{"cadeira", arquivo, {}, true, 5 * ESPACO, 0, Colisao::NENHUMA, p}};
}

inline std::vector<Receita> especiesDaFloresta() {
    const std::string pasta = std::string(PASTA_MODELOS) + "/floresta/";
    using F = OpcoesModelo::Folhas;
    return {
        {"pinheiro", pasta + "pinheiro.glb", {true, F::COPA, 0, {1, 1, 1}}, true, 0, 1.4f, Colisao::TRONCO, {}, 8, 256}, // só 4.660 triângulos: de perto, o 3D sai mais barato que a foto
        {"olmo", pasta + "olmo.glb", {true, F::COPA, 0, {1.1f, 1.15f, 0.95f}, 5000}, true, 0, 1.3f, Colisao::TRONCO, {}, 8, 256, 14}, // 38 mil triângulos, quase todos em galhinhos
        {"pedra", pasta + "pedra.glb", {true, F::COPA, 0, {0.8f, 0.8f, 0.8f}}, true, 0, 3.5f, Colisao::MALHA, {}},
        {"pedra com musgo", pasta + "pedra_musgo.glb", {true, F::COPA, 0, {0.55f, 0.5f, 0.6f}}, true, 0, 3.5f, Colisao::MALHA, {}},
        {"arco", pasta + "arco.glb", {true, F::COPA, 0, {1, 1, 1}}, true, 0, 3.5f, Colisao::MALHA, {}},
        {"flores", pasta + "flores.glb", {true, F::CIMA, 2.2f, {0.8f, 0.8f, 0.8f}}, false, 30, 0, Colisao::NENHUMA, {}},
        {"capim", pasta + "capim.glb", {true, F::CIMA, 0.32f, {0.24f, 0.33f, 0.26f}}, false, 20, 0, Colisao::NENHUMA, {}},
        {"graveto", pasta + "graveto.glb", {true, F::CIMA, 0, {1, 1, 1}}, false, 18, 0, Colisao::NENHUMA, {}},
        {"montanha", pasta + "montanha.glb", {true, F::COPA, 0, {1, 1, 1}}, true, 0, 1, Colisao::NENHUMA, {}, 8, 512, 0, true},
    };
}

class Plantador {
    const Terreno& t;
    uint32_t semente = 20261224;

    float acaso() { // xorshift: sempre a mesma floresta
        semente ^= semente << 13;
        semente ^= semente >> 17;
        semente ^= semente << 5;
        return static_cast<float>(semente & 0xffffffu) / 16777216.0f;
    }
    float acaso(float a, float b) { return a + (b - a) * acaso(); }

public:
    static constexpr float LAGO_X = 45, LAGO_Z = -35;
    explicit Plantador(const Terreno& terreno) : t(terreno) {}

    static float lago(float x, float z) { return std::hypot(x - LAGO_X, z - LAGO_Z); }
    // Uma trilha que serpenteia do começo até o fundo do vale.
    static float trilha(float x, float z) { return z > 12 ? std::hypot(x, z - 12) : std::abs(x - 7 * std::sin((z - 3) * 0.055f) * std::min(1.0f, (3 - z) / 25)); }
    // Manchas de mata fechada e clareiras, de -1 a 1.
    static float mata(float x, float z) { return std::sin(x * 0.061f + 1.3f) * std::cos(z * 0.053f - 0.4f) * 0.6f + std::sin((x + z) * 0.031f) * 0.4f; }

    float plano(float x, float z) const { // 1 = chão reto
        return t.normal(static_cast<int>(std::round(x - Terreno::ORIGEM_X)), static_cast<int>(std::round(z - Terreno::ORIGEM_Z))).y;
    }
    Instancia em(float x, float z, float escala, float giro, float afundar) const { return {{x, t.altura(x, z) - afundar, z}, escala, giro, 1}; }

    // Percorre o vale em uma grade torta: espalhado, mas sem amontoar.
    template <class F> void espalhar(float passo, F&& f) {
        for (float z = -160; z < 62; z += passo)
            for (float x = -108; x < 108; x += passo) f(x + acaso(0, passo), z + acaso(0, passo));
    }

    std::vector<Receita> floresta() {
        std::vector<Receita> r = especiesDaFloresta();
        enum { PINHEIRO, PEDRA = 2, MUSGO, FLORES = 5, CAPIM, GRAVETO }; // na ordem de especiesDaFloresta
        const auto por = [&](int e, float x, float z, float escala, float afundar) { r[static_cast<size_t>(e)].lugares.push_back(em(x, z, escala, acaso(0, glm::two_pi<float>()), afundar)); };

        const auto livre = [&](float x, float z, float folga) { return trilha(x, z) > folga && std::hypot(x, z - 3) > folga + 1.5f && lago(x, z) > 22; };
        // Mata fechada de pinheiros altos, bem juntos.
        espalhar(4.9f, [&](float x, float z) {
            const float m = mata(x, z), p = plano(x, z);
            if (!livre(x, z, 2.6f) || p < 0.80f || acaso() > 0.72f + 0.25f * m) return;
            // Na ladeira, o pé largo do tronco precisa entrar mais na terra.
            const float e = acaso(0.42f, 0.80f);
            por(PINHEIRO, x, z, e, 0.2f + 2.2f * e * std::sqrt(1 - p * p) / p);
        });
        // Mudas e pinheiros novos, que fecham a vista na altura dos olhos.
        espalhar(5.5f, [&](float x, float z) {
            if (livre(x, z, 2.2f) && plano(x, z) > 0.8f && acaso() < 0.5f) {
                const float e = acaso(0.05f, 0.18f);
                por(PINHEIRO, x, z, e, 41 * e * 0.40f); // enterra o tronco: a copa começa no chão
            }
        });
        // Pedras com musgo, também na beira da trilha.
        espalhar(7.0f, [&](float x, float z) {
            if (!livre(x, z, 1.7f) || plano(x, z) < 0.7f || acaso() > 0.45f) return;
            if (acaso() < 0.45f) {
                const float e = acaso(0.3f, 1.1f);
                por(PEDRA, x, z, e, 0.6f * e);
            } else {
                const float e = acaso(1.0f, 4.5f);
                por(MUSGO, x, z, e, 0.08f * e);
            }
        });
        espalhar(1.7f, [&](float x, float z) {
            if (plano(x, z) < 0.85f || lago(x, z) < 20 || trilha(x, z) < 1.3f) return;
            // Mais capim perto da trilha e nas clareiras, onde bate sol.
            const float sol = trilha(x, z) < 6 ? 0.25f : 0.0f, chance = 0.62f - 0.25f * mata(x, z) + sol;
            if (acaso() < chance) por(CAPIM, x, z, acaso(0.55f, 1.15f), 0.05f);
            else if (acaso() < 0.05f + 0.3f * sol) por(FLORES, x, z, acaso(0.35f, 0.65f), 0.1f);
        });
        espalhar(6.0f, [&](float x, float z) {
            if (plano(x, z) > 0.88f && lago(x, z) > 24 && acaso() < 0.6f) por(GRAVETO, x, z, acaso(1.0f, 4.0f), -0.01f);
        });
        // Embaralha: ao diminuir a quantidade, a floresta fica rala por igual.
        for (Receita& e : r)
            for (size_t k = e.lugares.size(); k > 1; --k) std::swap(e.lugares[k - 1], e.lugares[static_cast<size_t>(acaso() * static_cast<float>(k))]);
        // O que este cenário não usa (olmo, arco e montanha) nem é carregado.
        std::erase_if(r, [](const Receita& e) { return e.lugares.empty(); });
        return r;
    }

    // Um exemplar de cada, em fila, para conferir os modelos.
    std::vector<Receita> vitrine() const {
        std::vector<Receita> r = especiesDaFloresta();
        const float x[] = {-13, -3, 5, 8.5f, 14, -7.5f, 1.5f, 3, 60}, z[] = {-14, -14, -8, -6, -12, -5, -3, -1.5f, -300}, e[] = {0.3f, 0.45f, 0.8f, 2, 6, 0.8f, 1.2f, 2, 0.6f};
        for (size_t k = 0; k < r.size(); ++k) r[k].lugares.push_back(em(x[k], z[k], e[k], 0, 0));
        return r;
    }
};
