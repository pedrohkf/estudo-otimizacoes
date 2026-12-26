#pragma once
#include <span>

#include "graficos/instancia.hpp"
#include "graficos/recurso_gl.hpp"

// As instâncias na GPU, reenviadas a cada quadro.
class BufferInstancias {
public:
    void ligarA(const ArranjoVertices& vao) const;
    void enviar(std::span<const Instancia> instancias) const;

private:
    Buffer buffer = Buffer::criar();
};
