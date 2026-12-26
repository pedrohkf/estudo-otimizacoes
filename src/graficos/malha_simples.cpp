#include "graficos/malha_simples.hpp"

#include <cmath>
#include <cstddef>

#include <glm/gtc/constants.hpp>

MalhaSimples::MalhaSimples(const std::vector<Vertice>& vertices, const std::vector<GLuint>& indices)
    : totalIndices(static_cast<GLsizei>(indices.size())) {
    glBindVertexArray(vao.id());
    glBindBuffer(GL_ARRAY_BUFFER, bufferVertices.id());
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertice)), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, bufferIndices.id());
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(GLuint)), indices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertice), nullptr);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertice), reinterpret_cast<void*>(offsetof(Vertice, normal)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
}

void MalhaSimples::desenhar() const {
    glBindVertexArray(vao.id());
    glDrawElements(GL_TRIANGLES, totalIndices, GL_UNSIGNED_INT, nullptr);
}

MalhaSimples criarCapsula(glm::vec3 centro, glm::vec3 raio, float meio) {
    constexpr int VOLTAS = 24, ANEIS = 16; // ANEIS par: o do meio é repetido para formar o cilindro
    std::vector<MalhaSimples::Vertice> vertices;
    for (int a = 0; a <= ANEIS + 1; ++a) {
        const bool cima = a > ANEIS / 2;
        const float latitude = (static_cast<float>(cima ? a - 1 : a) / ANEIS - 0.5f) * glm::pi<float>();
        for (int k = 0; k <= VOLTAS; ++k) {
            const float longitude = static_cast<float>(k) / VOLTAS * glm::two_pi<float>();
            const glm::vec3 d(std::cos(latitude) * std::cos(longitude), std::sin(latitude), -std::cos(latitude) * std::sin(longitude));
            vertices.push_back({centro + d * raio + glm::vec3(0, cima ? meio : -meio, 0), glm::normalize(d / raio)});
        }
    }
    std::vector<GLuint> indices;
    constexpr GLuint n = VOLTAS + 1;
    for (GLuint a = 0; a <= ANEIS; ++a)
        for (GLuint k = 0; k < VOLTAS; ++k) {
            const GLuint baixo = a * n + k, alto = (a + 1) * n + k;
            indices.insert(indices.end(), {baixo, baixo + 1, alto + 1, baixo, alto + 1, alto});
        }
    return {vertices, indices};
}
