#pragma once
#include <vector>

#include <glm/glm.hpp>

#include "graficos/recurso_gl.hpp"

// Malha simples: só posição e normal, com uma cor para tudo.
class MalhaSimples {
public:
    struct Vertice {
        glm::vec3 posicao, normal;
    };

    MalhaSimples(const std::vector<Vertice>& vertices, const std::vector<GLuint>& indices);
    void desenhar() const;

private:
    ArranjoVertices vao = ArranjoVertices::criar();
    Buffer bufferVertices = Buffer::criar(), bufferIndices = Buffer::criar();
    GLsizei totalIndices;
};

// Esfera esticada em volta do centro: com meio > 0 vira uma cápsula em pé.
MalhaSimples criarCapsula(glm::vec3 centro, glm::vec3 raio, float meio);
