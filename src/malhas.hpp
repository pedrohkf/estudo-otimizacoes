#pragma once
#include <cmath>
#include <vector>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include "fisica.hpp"
#include "terreno.hpp"

// Malha simples: só posição e normal, com uma cor para tudo.
struct MalhaSimples {
    struct Vertice { glm::vec3 posicao, normal; };
    GLuint vao = 0;
    GLsizei indices = 0;

    MalhaSimples(const std::vector<Vertice>& v, const std::vector<GLuint>& idx) : indices(static_cast<GLsizei>(idx.size())) {
        GLuint b[2];
        glGenVertexArrays(1, &vao);
        glGenBuffers(2, b);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, b[0]);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(v.size() * sizeof v[0]), v.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, b[1]);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(idx.size() * sizeof idx[0]), idx.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof v[0], nullptr);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof v[0], reinterpret_cast<void*>(sizeof(glm::vec3)));
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
    }
    void desenhar() const {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, indices, GL_UNSIGNED_INT, nullptr);
    }
};

inline MalhaSimples malhaTerreno(const Terreno& t) {
    constexpr int L = Terreno::LADO;
    std::vector<MalhaSimples::Vertice> v;
    std::vector<GLuint> idx;
    for (int z = 0; z < L; ++z)
        for (int x = 0; x < L; ++x)
            v.push_back({{Terreno::ORIGEM_X + static_cast<float>(x), t.ponto(x, z), Terreno::ORIGEM_Z + static_cast<float>(z)}, t.normal(x, z)});
    const auto p = [](int x, int z) { return static_cast<GLuint>(Terreno::indice(x, z)); };
    for (int z = 0; z + 1 < L; ++z)
        for (int x = 0; x + 1 < L; ++x) // corte do canto (0,0) ao (1,1), como em Terreno::altura
            for (GLuint i : {p(x, z), p(x, z + 1), p(x + 1, z + 1), p(x, z), p(x + 1, z + 1), p(x + 1, z)}) idx.push_back(i);
    return {v, idx};
}

// Esfera esticada em volta do centro: com meio > 0 vira uma cápsula em pé.
inline MalhaSimples malhaCapsula(glm::vec3 centro, glm::vec3 raio, float meio) {
    constexpr int VOLTAS = 24, ANEIS = 16; // ANEIS par: o do meio é repetido para formar o cilindro
    std::vector<MalhaSimples::Vertice> v;
    std::vector<GLuint> idx;
    for (int a = 0; a <= ANEIS + 1; ++a) {
        const bool cima = a > ANEIS / 2;
        const float lat = (static_cast<float>(cima ? a - 1 : a) / ANEIS - 0.5f) * glm::pi<float>();
        for (int k = 0; k <= VOLTAS; ++k) {
            const float lon = static_cast<float>(k) / VOLTAS * glm::two_pi<float>();
            const glm::vec3 d(std::cos(lat) * std::cos(lon), std::sin(lat), -std::cos(lat) * std::sin(lon));
            v.push_back({centro + d * raio + glm::vec3(0, cima ? meio : -meio, 0), glm::normalize(d / raio)});
        }
    }
    constexpr GLuint n = VOLTAS + 1;
    for (GLuint a = 0; a <= ANEIS; ++a)
        for (GLuint k = 0; k < VOLTAS; ++k)
            for (GLuint i : {a * n + k, a * n + k + 1, (a + 1) * n + k + 1, a * n + k, (a + 1) * n + k + 1, (a + 1) * n + k}) idx.push_back(i);
    return {v, idx};
}

// Boneco provisório: uma cápsula do tamanho exato da física e uma viseira, que
// mostra para onde ele olha. A frente é -Z e a origem fica nos pés.
struct Boneco {
    MalhaSimples corpo = malhaCapsula({0, Fisica::ALTURA / 2, 0}, glm::vec3(Fisica::RAIO), Fisica::ALTURA / 2 - Fisica::RAIO);
    MalhaSimples viseira = malhaCapsula({0, 1.5f, -0.2f}, {0.2f, 0.09f, 0.15f}, 0);
};
