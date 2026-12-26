#pragma once
#include <array>
#include <cstddef>

#include <glm/glm.hpp>

// Os números de desempenho que o painel mostra.
struct Metricas {
    double fps = 0, msQuadro = 0, msGpu = 0, msCpu = 0;
    glm::ivec2 tamanho{0};
    std::array<float, 120> historico{}; // ms dos últimos quadros
    size_t posicao = 0;

    void registrar(float ms) {
        historico[posicao] = ms;
        posicao = (posicao + 1) % historico.size();
    }
};
