#pragma once
#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

#include "graficos/dados_modelo.hpp"

// Contas sobre a malha de um modelo, antes de ela ir para a GPU.

struct FormaModelo {
    glm::vec3 minimo{1e30f}, maximo{-1e30f};
    float raio = 0;       // da esfera que envolve o modelo, a partir do centro
    glm::vec2 eixo{0};    // do giro, em x e z: o tronco, em árvores, ou o centro
    float raioTronco = 0; // na altura do peito, se for árvore

    glm::vec3 centro() const { return (minimo + maximo) / 2.0f; }
    // Deslocamento que põe a base no chão e o eixo do giro na origem.
    glm::vec3 apoio() const { return {-eixo.x, -minimo.y, -eixo.y}; }
};

// Malha para a física.
struct Solido {
    std::vector<glm::vec3> pontos;
    std::vector<uint32_t> indices;
};

// Joga fora as peças soltas (cada tufo de capim) distantes do centro.
void recortar(std::vector<Grupo>& grupos, float distancia);

// Tira os vértices que nenhum triângulo usa e os grupos sem triângulos.
void limparSobras(std::vector<Grupo>& grupos);

FormaModelo medirForma(const std::vector<Grupo>& grupos, bool natural);

// Folhas são cartões soltos: com a normal de cada um, a copa ficaria toda
// manchada. Apontando para fora da copa, a luz cai macia sobre o conjunto.
void ajustarNormaisDasFolhas(std::vector<Grupo>& grupos, OpcoesModelo::Folhas direcao);

// Madeira e pedra, sem folhas, já apoiadas no chão.
Solido extrairSolido(const std::vector<Grupo>& grupos, glm::vec3 apoio);

// Versão mais leve da árvore: todas as folhas e só os galhos maiores. Os
// galhinhos gastam a maior parte dos triângulos e ficam escondidos na copa.
std::vector<Grupo> simplificarGalhos(std::vector<Grupo> grupos, int maximoTriangulos);
