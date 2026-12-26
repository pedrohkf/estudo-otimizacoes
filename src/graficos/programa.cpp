#include "graficos/programa.hpp"

#include <fstream>
#include <stdexcept>

#include <glm/gtc/type_ptr.hpp>

namespace {

struct ShaderCompilado {
    GLuint id;

    ShaderCompilado(GLenum tipo, const std::string& nome) : id(glCreateShader(tipo)) {
        const std::string codigo = lerShader(nome);
        const char* texto = codigo.c_str();
        glShaderSource(id, 1, &texto, nullptr);
        glCompileShader(id);
        GLint ok = 0;
        glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[2048];
            glGetShaderInfoLog(id, sizeof log, nullptr, log);
            glDeleteShader(id);
            throw std::runtime_error("erro em " + nome + ":\n" + log);
        }
    }
    ~ShaderCompilado() { glDeleteShader(id); }
    ShaderCompilado(const ShaderCompilado&) = delete;
    ShaderCompilado& operator=(const ShaderCompilado&) = delete;
};

} // namespace

std::string lerShader(const std::string& nome) {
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

Programa::Programa(const std::string& vertices, const std::string& pixels) {
    const ShaderCompilado v(GL_VERTEX_SHADER, vertices);
    const ShaderCompilado p(GL_FRAGMENT_SHADER, pixels);
    recurso = Recurso<recurso_gl::Programa>::criar();
    glAttachShader(recurso.id(), v.id);
    glAttachShader(recurso.id(), p.id);
    glLinkProgram(recurso.id());
    GLint ok = 0;
    glGetProgramiv(recurso.id(), GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetProgramInfoLog(recurso.id(), sizeof log, nullptr, log);
        throw std::runtime_error("erro ao ligar " + vertices + " + " + pixels + ":\n" + log);
    }
}

void Programa::enviar(const char* nome, int valor) const {
    glUniform1i(local(nome), valor);
}
void Programa::enviar(const char* nome, float valor) const {
    glUniform1f(local(nome), valor);
}
void Programa::enviar(const char* nome, const glm::vec2& valor) const {
    glUniform2fv(local(nome), 1, glm::value_ptr(valor));
}
void Programa::enviar(const char* nome, const glm::vec3& valor) const {
    glUniform3fv(local(nome), 1, glm::value_ptr(valor));
}
void Programa::enviar(const char* nome, const glm::vec4& valor) const {
    glUniform4fv(local(nome), 1, glm::value_ptr(valor));
}
void Programa::enviar(const char* nome, const glm::mat4& valor) const {
    glUniformMatrix4fv(local(nome), 1, GL_FALSE, glm::value_ptr(valor));
}

void Programa::enviarTextura(const char* nome, int unidade, GLuint textura) const {
    glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unidade));
    glBindTexture(GL_TEXTURE_2D, textura);
    enviar(nome, unidade);
}
