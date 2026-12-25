#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include <glm/glm.hpp>

// O relevo do vale: uma grade de alturas. O desenho e a física usam esta mesma
// grade e os mesmos triângulos, então o personagem pisa exatamente no que se vê.
class Terreno {
public:
    static constexpr int LADO = 256;       // pontos por lado, a 1 metro um do outro
    static constexpr float ORIGEM_X = -127.5f, ORIGEM_Z = -177.5f;
    std::vector<float> alturas;
    bool plano;

    explicit Terreno(bool tudoPlano) : alturas(static_cast<size_t>(LADO) * LADO, 0.0f), plano(tudoPlano) {
        if (plano) return;
        for (int z = 0; z < LADO; ++z)
            for (int x = 0; x < LADO; ++x)
                alturas[indice(x, z)] = relevo(ORIGEM_X + static_cast<float>(x), ORIGEM_Z + static_cast<float>(z));
    }

    static size_t indice(int x, int z) { return static_cast<size_t>(z) * LADO + static_cast<size_t>(x); }

    float ponto(int x, int z) const { return alturas[indice(std::clamp(x, 0, LADO - 1), std::clamp(z, 0, LADO - 1))]; }

    // Altura em qualquer lugar, no triângulo certo. Cada quadrado é cortado do
    // canto (0,0) ao (1,1), do mesmo jeito que a física corta.
    float altura(float x, float z) const {
        const float gx = std::clamp(x - ORIGEM_X, 0.0f, LADO - 1.001f), gz = std::clamp(z - ORIGEM_Z, 0.0f, LADO - 1.001f);
        const int ix = static_cast<int>(gx), iz = static_cast<int>(gz);
        const float fx = gx - static_cast<float>(ix), fz = gz - static_cast<float>(iz);
        const float a = ponto(ix, iz), d = ponto(ix + 1, iz + 1);
        if (fz > fx) {
            const float b = ponto(ix, iz + 1);
            return a + fz * (b - a) + fx * (d - b);
        }
        const float b = ponto(ix + 1, iz);
        return a + fx * (b - a) + fz * (d - b);
    }

    glm::vec3 normal(int x, int z) const {
        return glm::normalize(glm::vec3(ponto(x - 1, z) - ponto(x + 1, z), 2.0f, ponto(x, z - 1) - ponto(x, z + 1)));
    }

private:
    static float suave(float a, float b, float x) {
        const float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f);
        return t * t * (3 - 2 * t);
    }
    static float sorteio(int x, int z) { // sempre o mesmo valor para o mesmo ponto
        uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(z) * 668265263u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return static_cast<float>((h ^ (h >> 16)) & 0xffffu) / 65535.0f * 2 - 1;
    }
    static float ruido(float x, float z) {
        const float ix = std::floor(x), iz = std::floor(z);
        const float fx = suave(0, 1, x - ix), fz = suave(0, 1, z - iz);
        const int i = static_cast<int>(ix), j = static_cast<int>(iz);
        return glm::mix(glm::mix(sorteio(i, j), sorteio(i + 1, j), fx), glm::mix(sorteio(i, j + 1), sorteio(i + 1, j + 1), fx), fz);
    }

    static float relevo(float x, float z) {
        // Morros grandes somados a ondulações cada vez menores.
        float h = 0, tamanho = 55, forca = 7;
        for (int i = 0; i < 4; ++i) {
            h += ruido(x / tamanho + 17, z / tamanho + 31) * forca;
            tamanho *= 0.5f;
            forca *= 0.42f;
        }
        h *= suave(4, 28, std::hypot(x, z)); // plano onde o personagem começa
        // Baixada do futuro lago.
        h = glm::mix(-5.0f, h, suave(8, 30, std::hypot(x - 45, z + 35)));
        // Montanhas em volta: íngremes demais para subir, fecham o vale.
        constexpr float meio = (LADO - 1) / 2.0f;
        const float borda = std::max(std::abs(x - ORIGEM_X - meio), std::abs(z - ORIGEM_Z - meio)) / meio;
        return h + suave(0.77f, 0.98f, borda) * (38 + 8 * ruido(x / 14, z / 14));
    }
};
