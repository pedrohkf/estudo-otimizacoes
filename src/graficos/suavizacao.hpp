#pragma once
#include <glm/glm.hpp>

#include "graficos/programa.hpp"
#include "graficos/recurso_gl.hpp"

// Antialiasing. A cena é desenhada em uma imagem à parte e depois vai para o
// destino. MSAA: vários testes de cobertura por pixel, e a média no final.
// FXAA: procura bordas na imagem pronta e as mistura.
class Suavizacao {
public:
    Suavizacao();

    // resolucao: % do tamanho final em que a cena é desenhada. Devolve esse tamanho.
    glm::ivec2 comecar(glm::ivec2 tamanhoFinal, int msaa, bool fxaa, int resolucao);
    void terminar();

private:
    Framebuffer fboMulti = Framebuffer::criar(), fboSimples = Framebuffer::criar();
    Renderbuffer corMulti = Renderbuffer::criar(), profundidade = Renderbuffer::criar();
    ArranjoVertices vao = ArranjoVertices::criar();
    Textura imagem = Textura::criar();
    Programa programaFxaa{"tela.vert", "fxaa.frag"};

    glm::ivec2 interno{0}, tamanhoDestino{0};
    int amostras = -1, maximoAmostras = 0;
    GLint destino = 0;
    bool ativa = false, usarFxaa = false;

    void preparar(glm::ivec2 tamanho, int novasAmostras);
    void aplicarFxaa() const;
    void copiarParaDestino() const;
};
