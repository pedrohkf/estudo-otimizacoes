#pragma once
#include <vector>

#include <glad/gl.h>
#include <glm/glm.hpp>

struct VerticeModelo {
    glm::vec3 posicao{0}, normal{0, 1, 0};
    glm::vec4 tangente{0}; // w = 0 quer dizer "sem tangente": o shader ignora o normal map
    glm::vec2 uv{0};
};

// Como preparar o modelo ao abrir.
struct OpcoesModelo {
    enum class Folhas { COPA, CIMA };
    bool natural = false;         // planta ou pedra: sem metal, com folhas e apoiada pelo tronco
    Folhas folhas = Folhas::COPA; // COPA: luz como em uma bola de folhas. CIMA: como no chão, para capim
    float recorte = 0;            // fica só com as peças até esta distância do centro; 0 = tudo
    glm::vec3 tom{1};             // multiplica a cor, para os modelos combinarem entre si
    int galhosLonge = 0;          // árvore: triângulos de madeira na versão simplificada; 0 = não criar
};

// As texturas pertencem a TexturasModelo; aqui ficam só os números delas.
struct Material {
    GLuint cor = 0, metalRugosidade = 0, normal = 0;
    glm::vec4 fatorCor{1};
    float metal = 1, rugosidade = 1;
    float corteAlfa = 0; // 0 = opaco
    bool folha = false, doisLados = false;
};

// Tudo que usa o mesmo material vira uma malha só. Uma árvore pode vir com
// centenas de galhos separados, e cada um seria uma chamada de desenho.
struct Grupo {
    Material material;
    std::vector<VerticeModelo> vertices;
    std::vector<GLuint> indices;
};
