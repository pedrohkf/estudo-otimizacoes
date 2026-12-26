#include "graficos/texturas_modelo.hpp"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>

#include <cgltf.h>
#include <glm/glm.hpp>
#include <stb_image.h>

namespace {

constexpr unsigned char OPACO = 128; // alfa a partir do qual o pixel conta como folha

// Uma versão menor da imagem. Alfa 1 = há cor ali; 0 = só fundo.
struct NivelCor {
    int largura, altura;
    std::vector<glm::vec4> cores;

    NivelCor(int l, int a) : largura(l), altura(a), cores(static_cast<size_t>(l) * static_cast<size_t>(a)) {}

    // Fora da imagem, usa o pixel da borda.
    glm::vec4& em(int x, int y) { return cores[indice(x, y)]; }
    const glm::vec4& em(int x, int y) const { return cores[indice(x, y)]; }

private:
    size_t indice(int x, int y) const {
        return static_cast<size_t>(std::min(y, altura - 1)) * static_cast<size_t>(largura) + static_cast<size_t>(std::min(x, largura - 1));
    }
};

// Metade do tamanho, com a média só dos pixels que têm cor.
NivelCor reduzir(const NivelCor& maior) {
    NivelCor menor(std::max(maior.largura / 2, 1), std::max(maior.altura / 2, 1));
    for (int y = 0; y < menor.altura; ++y)
        for (int x = 0; x < menor.largura; ++x) {
            glm::vec4 soma(0);
            for (int k = 0; k < 4; ++k) soma += maior.em(x * 2 + k % 2, y * 2 + k / 2);
            menor.em(x, y) = soma.a > 0 ? soma / soma.a : soma;
        }
    return menor;
}

// O fundo transparente de uma folha costuma ser branco ou preto, e vaza para
// a borda quando a textura diminui. Aqui ele recebe a cor da folha mais perto:
// reduz a imagem contando só o que é opaco e usa o resultado no que é fundo.
void preencherFundo(unsigned char* rgba, int largura, int altura) {
    std::vector<NivelCor> niveis{NivelCor(largura, altura)};
    for (size_t i = 0; i < niveis[0].cores.size(); ++i)
        if (const unsigned char* p = rgba + i * 4; p[3] >= OPACO) niveis[0].cores[i] = {p[0], p[1], p[2], 1};
    while (niveis.back().largura > 1 || niveis.back().altura > 1) niveis.push_back(reduzir(niveis.back()));

    for (int y = 0; y < altura; ++y)
        for (int x = 0; x < largura; ++x) {
            unsigned char* p = rgba + (static_cast<size_t>(y) * static_cast<size_t>(largura) + static_cast<size_t>(x)) * 4;
            if (p[3] >= OPACO) continue;
            for (size_t k = 1; k < niveis.size(); ++k) {
                const glm::vec4 cor = niveis[k].em(x >> k, y >> k);
                if (cor.a <= 0) continue;
                for (int canal = 0; canal < 3; ++canal) p[canal] = static_cast<unsigned char>(cor[canal]);
                break;
            }
        }
}

} // namespace

GLuint TexturasModelo::criar(const unsigned char* rgba, int largura, int altura, bool srgb) {
    texturas.push_back(Textura::criar());
    glBindTexture(GL_TEXTURE_2D, texturas.back().id());
    // Cor é salva em sRGB. A GPU converte para luz linear ao ler a textura.
    glTexImage2D(GL_TEXTURE_2D, 0, srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, largura, altura, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return texturas.back().id();
}

GLuint TexturasModelo::branca() {
    constexpr unsigned char BRANCO[] = {255, 255, 255, 255};
    if (!idBranca) idBranca = criar(BRANCO, 1, 1, false);
    return idBranca;
}

GLuint TexturasModelo::normalPlana() {
    constexpr unsigned char PARA_CIMA[] = {128, 128, 255, 255};
    if (!idNormalPlana) idNormalPlana = criar(PARA_CIMA, 1, 1, false);
    return idNormalPlana;
}

GLuint TexturasModelo::ler(const cgltf_texture_view& vista, bool srgb, GLuint padrao) {
    if (!vista.texture || !vista.texture->image) return padrao;
    const cgltf_image* imagem = vista.texture->image;
    const auto chave = std::make_pair(imagem, srgb);
    if (const auto pronta = porImagem.find(chave); pronta != porImagem.end()) return pronta->second;
    if (!imagem->buffer_view) throw std::runtime_error("textura fora do arquivo: exporte o modelo como .glb");

    int largura, altura, canais;
    const std::unique_ptr<unsigned char, decltype(&stbi_image_free)> pixels(
        stbi_load_from_memory(cgltf_buffer_view_data(imagem->buffer_view), static_cast<int>(imagem->buffer_view->size), &largura, &altura,
                              &canais, 4),
        stbi_image_free);
    if (!pixels) throw std::runtime_error(std::string("textura invalida: ") + stbi_failure_reason());
    if (canais == 4 && srgb) preencherFundo(pixels.get(), largura, altura);
    totalBytes += static_cast<size_t>(largura) * static_cast<size_t>(altura) * 4 * 4 / 3; // os mipmaps somam 1/3
    return porImagem[chave] = criar(pixels.get(), largura, altura, srgb);
}
