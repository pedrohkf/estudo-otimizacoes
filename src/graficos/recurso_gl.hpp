#pragma once
#include <utility>

#include <glad/gl.h>

// Dono de um objeto do OpenGL: apaga sozinho ao sair de escopo e não pode ser
// copiado, só movido. Criado vazio; use criar() para pedir um à GPU.
template <class Tipo>
class Recurso {
public:
    Recurso() = default;
    Recurso(Recurso&& outro) noexcept : id_(std::exchange(outro.id_, 0)) {}
    Recurso& operator=(Recurso&& outro) noexcept {
        std::swap(id_, outro.id_);
        return *this;
    }
    ~Recurso() {
        if (id_) Tipo::apagar(id_);
    }

    static Recurso criar() {
        Recurso novo;
        novo.id_ = Tipo::criar();
        return novo;
    }

    GLuint id() const { return id_; }
    explicit operator bool() const { return id_ != 0; }

private:
    GLuint id_ = 0;
};

namespace recurso_gl {

struct Textura {
    static GLuint criar() {
        GLuint id = 0;
        glGenTextures(1, &id);
        return id;
    }
    static void apagar(GLuint id) { glDeleteTextures(1, &id); }
};
struct Buffer {
    static GLuint criar() {
        GLuint id = 0;
        glGenBuffers(1, &id);
        return id;
    }
    static void apagar(GLuint id) { glDeleteBuffers(1, &id); }
};
struct ArranjoVertices {
    static GLuint criar() {
        GLuint id = 0;
        glGenVertexArrays(1, &id);
        return id;
    }
    static void apagar(GLuint id) { glDeleteVertexArrays(1, &id); }
};
struct Framebuffer {
    static GLuint criar() {
        GLuint id = 0;
        glGenFramebuffers(1, &id);
        return id;
    }
    static void apagar(GLuint id) { glDeleteFramebuffers(1, &id); }
};
struct Renderbuffer {
    static GLuint criar() {
        GLuint id = 0;
        glGenRenderbuffers(1, &id);
        return id;
    }
    static void apagar(GLuint id) { glDeleteRenderbuffers(1, &id); }
};
struct Consulta {
    static GLuint criar() {
        GLuint id = 0;
        glGenQueries(1, &id);
        return id;
    }
    static void apagar(GLuint id) { glDeleteQueries(1, &id); }
};
struct Programa {
    static GLuint criar() { return glCreateProgram(); }
    static void apagar(GLuint id) { glDeleteProgram(id); }
};

} // namespace recurso_gl

using Textura = Recurso<recurso_gl::Textura>;
using Buffer = Recurso<recurso_gl::Buffer>;
using ArranjoVertices = Recurso<recurso_gl::ArranjoVertices>; // o VAO
using Framebuffer = Recurso<recurso_gl::Framebuffer>;
using Renderbuffer = Recurso<recurso_gl::Renderbuffer>;
using Consulta = Recurso<recurso_gl::Consulta>;
