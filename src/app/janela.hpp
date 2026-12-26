#pragma once

struct GLFWwindow;

// A janela e o contexto do OpenGL. Tudo que usa a GPU precisa sair de escopo
// antes dela.
class Janela {
public:
    explicit Janela(bool visivel);
    ~Janela();
    Janela(const Janela&) = delete;
    Janela& operator=(const Janela&) = delete;

    GLFWwindow* glfw() const { return janela; }

private:
    GLFWwindow* janela = nullptr;
};
