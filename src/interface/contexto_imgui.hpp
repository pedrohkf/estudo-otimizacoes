#pragma once

struct GLFWwindow;

// Liga a Dear ImGui à janela e desliga ao sair de escopo. Crie depois de
// registrar os callbacks da janela: ela guarda os antigos e chama os dois.
class ContextoImgui {
public:
    explicit ContextoImgui(GLFWwindow* janela);
    ~ContextoImgui();
    ContextoImgui(const ContextoImgui&) = delete;
    ContextoImgui& operator=(const ContextoImgui&) = delete;

    void comecarQuadro();
    void terminarQuadro(); // fecha os painéis; ainda não desenha
    void desenhar();
};
