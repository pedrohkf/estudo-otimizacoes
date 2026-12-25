#pragma once
#include <fstream>
#include <stdexcept>
#include <string>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

// Lê um shader e resolve as linhas #include "arquivo", que o GLSL não tem.
inline std::string lerShader(const std::string& nome) {
    const std::string caminho = std::string(PASTA_SHADERS) + "/" + nome;
    std::ifstream arquivo(caminho);
    if (!arquivo) throw std::runtime_error("nao abriu o shader " + caminho);
    std::string codigo, linha;
    while (std::getline(arquivo, linha)) {
        if (linha.starts_with("#include \"")) codigo += lerShader(linha.substr(10, linha.rfind('"') - 10));
        else codigo += linha + "\n";
    }
    return codigo;
}

inline GLuint compilar(GLenum tipo, const std::string& nome) {
    const std::string codigo = lerShader(nome);
    const char* ptr = codigo.c_str();

    const GLuint s = glCreateShader(tipo);
    glShaderSource(s, 1, &ptr, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(s, sizeof log, nullptr, log);
        throw std::runtime_error("erro em " + nome + ":\n" + log);
    }
    return s;
}

inline GLuint criarPrograma(const std::string& vert, const std::string& frag) {
    const GLuint v = compilar(GL_VERTEX_SHADER, vert);
    const GLuint f = compilar(GL_FRAGMENT_SHADER, frag);
    const GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    glDeleteShader(v);
    glDeleteShader(f);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetProgramInfoLog(p, sizeof log, nullptr, log);
        throw std::runtime_error("erro ao ligar " + vert + " + " + frag + ":\n" + log);
    }
    return p;
}

// Atalhos para mandar valores ao shader que está em uso.
inline GLint local(GLuint p, const char* nome) { return glGetUniformLocation(p, nome); }
inline void uniforme(GLuint p, const char* n, int v) { glUniform1i(local(p, n), v); }
inline void uniforme(GLuint p, const char* n, float v) { glUniform1f(local(p, n), v); }
inline void uniforme(GLuint p, const char* n, const glm::vec2& v) { glUniform2fv(local(p, n), 1, glm::value_ptr(v)); }
inline void uniforme(GLuint p, const char* n, const glm::vec3& v) { glUniform3fv(local(p, n), 1, glm::value_ptr(v)); }
inline void uniforme(GLuint p, const char* n, const glm::vec4& v) { glUniform4fv(local(p, n), 1, glm::value_ptr(v)); }
inline void uniforme(GLuint p, const char* n, const glm::mat4& m) { glUniformMatrix4fv(local(p, n), 1, GL_FALSE, glm::value_ptr(m)); }
inline void usarTextura(GLuint p, const char* n, int unidade, GLuint textura) {
    glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unidade));
    glBindTexture(GL_TEXTURE_2D, textura);
    uniforme(p, n, unidade);
}
