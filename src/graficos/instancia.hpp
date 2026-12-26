#pragma once
#include <glm/glm.hpp>

// Uma cópia de um modelo na cena. Vai para a GPU exatamente neste formato.
struct Instancia {
    glm::vec3 lugar;
    float escala, giro;
    float mistura; // 1 = todo 3D, 0 = todo impostor; negativo = versão simplificada
};
