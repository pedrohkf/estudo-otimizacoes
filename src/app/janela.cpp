#include "app/janela.hpp"

#include <cstdio>
#include <stdexcept>

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

Janela::Janela(bool visivel) {
    glfwSetErrorCallback([](int codigo, const char* mensagem) { std::fprintf(stderr, "GLFW %d: %s\n", codigo, mensagem); });
    if (!glfwInit()) throw std::runtime_error("nao iniciou o GLFW");
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE, visivel ? GLFW_TRUE : GLFW_FALSE);
    janela = glfwCreateWindow(1280, 720, "Impostor demo", nullptr, nullptr);
    if (janela) glfwMakeContextCurrent(janela);
    if (!janela || !gladLoadGL(glfwGetProcAddress)) {
        glfwTerminate();
        throw std::runtime_error("nao abriu uma janela com OpenGL 3.3");
    }
    std::printf("GPU: %s\nOpenGL: %s\n", reinterpret_cast<const char*>(glGetString(GL_RENDERER)),
                reinterpret_cast<const char*>(glGetString(GL_VERSION)));
}

Janela::~Janela() {
    glfwTerminate();
}
