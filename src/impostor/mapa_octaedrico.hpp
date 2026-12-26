#pragma once
#include <algorithm>
#include <cmath>

#include <glm/glm.hpp>

// Mapa hemi-octaédrico: dobra a metade de cima da esfera em um quadrado.
// Vizinhos no quadrado são ângulos vizinhos, o que permite misturar as fotos.
// O centro é a vista de cima, e as bordas são o horizonte.
// As mesmas contas estão em shaders/impostor.vert.
inline glm::vec3 direcaoDoQuadrado(glm::vec2 e) { // e em [-1, 1]
    const float x = (e.x + e.y) / 2, z = (e.x - e.y) / 2;
    return glm::normalize(glm::vec3(x, 1 - std::abs(x) - std::abs(z), z));
}
inline glm::vec2 quadradoDaDirecao(glm::vec3 d) {
    d.y = std::max(d.y, 0.0f); // não há fotos de baixo: usa a do horizonte
    d /= std::max(std::abs(d.x) + d.y + std::abs(d.z), 1e-6f);
    return {d.x + d.z, d.x - d.z};
}
