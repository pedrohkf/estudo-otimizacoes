#pragma once
#include <array>
#include <glad/gl.h>

// Mede quanto tempo a GPU gastou de verdade. O resultado só fica pronto alguns
// quadros depois, então usamos várias consultas em rodízio para nunca esperar.
class MedidorGpu {
    std::array<GLuint, 4> consultas{};
    std::array<bool, 4> pendente{};
    size_t atual = 0;
    bool medindo = false;

public:
    double ms = 0;

    MedidorGpu() { glGenQueries(static_cast<GLsizei>(consultas.size()), consultas.data()); }

    void comecar() {
        if (pendente[atual]) {
            GLint pronto = 0;
            glGetQueryObjectiv(consultas[atual], GL_QUERY_RESULT_AVAILABLE, &pronto);
            if (!pronto) return; // GPU atrasada: pula a medida deste quadro
            GLuint64 ns = 0;
            glGetQueryObjectui64v(consultas[atual], GL_QUERY_RESULT, &ns);
            ms = static_cast<double>(ns) / 1e6;
        }
        glBeginQuery(GL_TIME_ELAPSED, consultas[atual]);
        medindo = true;
    }
    void terminar() {
        if (!medindo) return;
        glEndQuery(GL_TIME_ELAPSED);
        pendente[atual] = true;
        atual = (atual + 1) % consultas.size();
        medindo = false;
    }
};
