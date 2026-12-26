#pragma once
#include <string>
#include <vector>

#include "graficos/dados_modelo.hpp"
#include "graficos/geometria_modelo.hpp"
#include "graficos/programa.hpp"
#include "graficos/recurso_gl.hpp"
#include "graficos/texturas_modelo.hpp"

// Pedaço do modelo desenhado com um único material (uma chamada de desenho).
struct Parte {
    ArranjoVertices vao = ArranjoVertices::criar();
    Buffer vertices = Buffer::criar(), indices = Buffer::criar();
    GLsizei totalIndices = 0;
    Material material;
};

// Uma versão do modelo na GPU.
struct Malha {
    std::vector<Parte> partes;
    size_t triangulos = 0;

    // Uma chamada por material desenha todos os objetos: isso é o instancing.
    void desenhar(const Programa& programa, int quantidade, bool msaa) const;
};

class Modelo {
public:
    Modelo() = default; // vazio
    explicit Modelo(const std::string& caminho, const OpcoesModelo& opcoes = {});

    Malha completa, simplificada; // a simplificada só existe se for pedida
    FormaModelo forma;
    Solido solido; // vazio se não for planta nem pedra
    size_t bytesMalha = 0;

    size_t bytesTexturas() const { return texturas.bytes(); }
    // Meia largura, em qualquer giro, e meia altura.
    glm::vec2 caixa() const;

private:
    TexturasModelo texturas;

    Malha enviar(const std::vector<Grupo>& grupos);
};
