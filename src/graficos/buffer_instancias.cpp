#include "graficos/buffer_instancias.hpp"

#include <cstddef>

void BufferInstancias::ligarA(const ArranjoVertices& vao) const {
    glBindVertexArray(vao.id());
    glBindBuffer(GL_ARRAY_BUFFER, buffer.id());
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(Instancia), nullptr); // lugar e escala
    glVertexAttribPointer(5, 2, GL_FLOAT, GL_FALSE, sizeof(Instancia),
                          reinterpret_cast<void*>(offsetof(Instancia, giro))); // giro e mistura
    for (const GLuint atributo : {4u, 5u}) {
        glEnableVertexAttribArray(atributo);
        glVertexAttribDivisor(atributo, 1); // avança 1 por objeto, e não por vértice
    }
}

void BufferInstancias::enviar(std::span<const Instancia> instancias) const {
    glBindBuffer(GL_ARRAY_BUFFER, buffer.id());
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(instancias.size_bytes()), instancias.data(), GL_STREAM_DRAW);
}
