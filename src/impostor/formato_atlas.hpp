#pragma once
#include <array>
#include <bit>
#include <cstddef>

#include <glad/gl.h>
#include <glm/glm.hpp>

#include "graficos/recurso_gl.hpp"
#include "impostor/compressao.hpp"
#include "impostor/mapa_octaedrico.hpp"

// Ângulos por lado e pixels por foto (potências de 2). Fotos maiores servem
// para objeto alto, que ocupa muita tela mesmo de longe.
struct MedidasAtlas {
    int grade = 16, foto = 128;

    int lado() const { return grade * foto; }
    // Versões menores. Para em 4 pixels por foto: abaixo disso as vizinhas se misturam.
    int niveis() const { return std::bit_width(static_cast<unsigned>(foto)) - 2; }
    // De onde a foto da coluna i, linha j, é tirada.
    glm::vec3 direcao(int i, int j) const { return direcaoDoQuadrado(glm::vec2(i, j) / static_cast<float>(grade - 1) * 2.0f - 1.0f); }
};

// Cada canal é uma textura com todas as fotos.
enum CanalAtlas : size_t { COR, NORMAL_PROFUNDIDADE, RUGOSIDADE_METAL, TOTAL_CANAIS };
using TexturasAtlas = std::array<Textura, TOTAL_CANAIS>;

struct FormatoCanal {
    GLint interno;
    GLenum formato;
    int componentes; // de 1 byte cada
    GLenum comprimido;
};
constexpr std::array<FormatoCanal, TOTAL_CANAIS> FORMATOS_ATLAS{{
    {GL_SRGB8_ALPHA8, GL_RGBA, 4, BC7_SRGB},
    {GL_RGBA8, GL_RGBA, 4, BC7},
    {GL_RG8, GL_RG, 2, BC5},
}};

// Da textura que está ligada.
inline void configurarFiltroAtlas(GLint reducao, int niveis) {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, reducao);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, niveis - 1);
}
