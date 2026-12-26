#pragma once
#include <string>

#include <glm/glm.hpp>

#include "graficos/recurso_gl.hpp"

// Erro se o framebuffer ligado agora não puder ser usado.
void conferirFramebuffer(const char* dono);

// Uma "tela" de tamanho fixo na memória da GPU, para fotos e medições. Fica
// ligada como destino do desenho desde a criação.
class AlvoForaDaTela {
public:
    explicit AlvoForaDaTela(glm::ivec2 tamanhoEmPixels);
    void salvarPpm(const std::string& caminho) const;

private:
    glm::ivec2 tamanho;
    Framebuffer fbo = Framebuffer::criar();
    Renderbuffer cor = Renderbuffer::criar(), profundidade = Renderbuffer::criar();
};
