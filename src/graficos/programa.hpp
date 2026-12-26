#pragma once
#include <string>

#include <glad/gl.h>
#include <glm/glm.hpp>

#include "graficos/recurso_gl.hpp"

// Lê um shader e resolve as linhas #include "arquivo", que o GLSL não tem.
std::string lerShader(const std::string& nome);

// Um par de shaders pronto para uso. Os valores vão para o programa que está em
// uso, então chame usar() antes de enviá-los.
class Programa {
public:
    Programa(const std::string& vertices, const std::string& pixels);

    void usar() const { glUseProgram(recurso.id()); }

    void enviar(const char* nome, int valor) const;
    void enviar(const char* nome, float valor) const;
    void enviar(const char* nome, const glm::vec2& valor) const;
    void enviar(const char* nome, const glm::vec3& valor) const;
    void enviar(const char* nome, const glm::vec4& valor) const;
    void enviar(const char* nome, const glm::mat4& valor) const;
    void enviarTextura(const char* nome, int unidade, GLuint textura) const;

private:
    Recurso<recurso_gl::Programa> recurso;

    GLint local(const char* nome) const { return glGetUniformLocation(recurso.id(), nome); }
};
