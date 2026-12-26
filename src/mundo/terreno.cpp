#include "mundo/terreno.hpp"

#include <cmath>
#include <cstdint>

namespace {

float suave(float a, float b, float x) {
    const float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3 - 2 * t);
}

float sorteio(int x, int z) { // sempre o mesmo valor para o mesmo ponto
    uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(z) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<float>((h ^ (h >> 16)) & 0xffffu) / 65535.0f * 2 - 1;
}

float ruido(float x, float z) {
    const float ix = std::floor(x), iz = std::floor(z);
    const float fx = suave(0, 1, x - ix), fz = suave(0, 1, z - iz);
    const int i = static_cast<int>(ix), j = static_cast<int>(iz);
    return glm::mix(glm::mix(sorteio(i, j), sorteio(i + 1, j), fx), glm::mix(sorteio(i, j + 1), sorteio(i + 1, j + 1), fx), fz);
}

} // namespace

Terreno::Terreno(bool tudoPlano) : alturas(static_cast<size_t>(LADO) * LADO, 0.0f), plano(tudoPlano) {
    if (plano) return;
    for (int z = 0; z < LADO; ++z)
        for (int x = 0; x < LADO; ++x) alturas[indice(x, z)] = relevo(ORIGEM_X + static_cast<float>(x), ORIGEM_Z + static_cast<float>(z));
}

float Terreno::relevo(float x, float z) {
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
