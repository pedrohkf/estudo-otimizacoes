#pragma once
#include <memory>
#include <optional>
#include <vector>

#include <glm/glm.hpp>

#include "graficos/programa.hpp"
#include "graficos/recurso_gl.hpp"
#include "mundo/especie.hpp"

// Janela que mostra as fotos. A GPU converte o canal escolhido em uma imagem
// comum só quando a escolha muda.
class JanelaAtlas {
public:
    bool aberta = false;
    int canal = 0;

    void desenhar(const std::vector<std::unique_ptr<Especie>>& especies, glm::vec3 camera);

private:
    struct Conversor {
        Programa programa{"tela.vert", "atlas_ver.frag"};
        ArranjoVertices vao = ArranjoVertices::criar();
        Framebuffer fbo = Framebuffer::criar();
        Textura imagem = Textura::criar();
    };
    std::optional<Conversor> conversor; // criado na primeira vez que a janela abre
    size_t especie = 0, especiePronta = 0;
    int canalPronto = -1;

    void escolherEspecie(const std::vector<std::unique_ptr<Especie>>& especies);
    void escolherCanal();
    void converter(const Atlas& atlas);
    void mostrarFotos(const Atlas& atlas, glm::vec3 direcaoCamera) const;
};
