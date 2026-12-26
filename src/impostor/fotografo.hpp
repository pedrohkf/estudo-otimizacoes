#pragma once
#include <string>

#include <glm/glm.hpp>

#include "graficos/modelo.hpp"
#include "impostor/formato_atlas.hpp"

// A esfera que cada foto enquadra.
struct Enquadramento {
    glm::vec3 centro{0};
    float raio = 0;
};

// Tira todas as fotos do modelo, já com as versões menores (mipmaps).
TexturasAtlas fotografar(const Modelo& modelo, const MedidasAtlas& medidas, const Enquadramento& enquadramento, bool natural);

// O código dos shaders das fotos: se mudar, as fotos salvas não servem mais.
std::string codigoDasFotos();
