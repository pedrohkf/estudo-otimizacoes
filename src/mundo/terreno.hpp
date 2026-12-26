#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>
#include <glm/glm.hpp>

// O relevo do vale: uma grade de alturas. O desenho e a física usam esta mesma
// grade e os mesmos triângulos, então o personagem pisa exatamente no que se vê.
class Terreno {
public:
    static constexpr int LADO = 256; // pontos por lado, a 1 metro um do outro
    static constexpr float ORIGEM_X = -127.5f, ORIGEM_Z = -177.5f;
    std::vector<float> alturas;
    bool plano;

    explicit Terreno(bool tudoPlano);

    // Liso, são só 2.
    size_t triangulos() const { return plano ? 2 : static_cast<size_t>(LADO - 1) * (LADO - 1) * 2; }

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
    static float relevo(float x, float z);
};
