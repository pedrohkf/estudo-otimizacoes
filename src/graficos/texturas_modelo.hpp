#pragma once
#include <cstddef>
#include <map>
#include <utility>
#include <vector>

#include "graficos/recurso_gl.hpp"

struct cgltf_image;
struct cgltf_texture_view;

// Dona das texturas de um modelo. Uma imagem usada por vários materiais vai
// para a GPU uma vez só.
class TexturasModelo {
public:
    GLuint ler(const cgltf_texture_view& vista, bool srgb, GLuint padrao);

    // De 1 pixel, para materiais sem textura.
    GLuint branca();
    GLuint normalPlana();

    size_t bytes() const { return totalBytes; } // sem contar as de 1 pixel

private:
    std::vector<Textura> texturas;
    std::map<std::pair<const cgltf_image*, bool>, GLuint> porImagem;
    GLuint idBranca = 0, idNormalPlana = 0;
    size_t totalBytes = 0;

    GLuint criar(const unsigned char* rgba, int largura, int altura, bool srgb);
};
