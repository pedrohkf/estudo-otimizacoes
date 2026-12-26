#include "impostor/compressao.hpp"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <thread>
#include <vector>

#include <bc7enc.h>

namespace {

constexpr int LADO_BLOCO = 4, PIXELS_BLOCO = LADO_BLOCO * LADO_BLOCO;
constexpr size_t BYTES_BLOCO = 16;

// Um canal do BC5: guarda o maior e o menor valor do bloco, e cada pixel
// aponta para um dos 8 degraus entre eles.
void comprimirCanal(const uint8_t* valores, uint8_t* saida) {
    const auto [menor, maior] = std::minmax_element(valores, valores + PIXELS_BLOCO);
    const int a = *maior, b = *menor;
    uint64_t indices = 0;
    if (a > b)
        for (int i = 0; i < PIXELS_BLOCO; ++i) {
            const int degrau = (2 * (a - valores[i]) * 7 + (a - b)) / (2 * (a - b)); // 0 = maior, 7 = menor
            const uint64_t indice = degrau == 0 ? 0 : degrau == 7 ? 1 : static_cast<uint64_t>(degrau + 1);
            indices |= indice << (3 * i);
        }
    saida[0] = static_cast<uint8_t>(a);
    saida[1] = static_cast<uint8_t>(b);
    for (int i = 0; i < 6; ++i) saida[2 + i] = static_cast<uint8_t>(indices >> (8 * i));
}

void comprimirBlocoBc5(const uint8_t* bloco, uint8_t* saida) {
    for (int c = 0; c < 2; ++c) {
        uint8_t canal[PIXELS_BLOCO];
        for (int i = 0; i < PIXELS_BLOCO; ++i) canal[i] = bloco[i * 2 + c];
        comprimirCanal(canal, saida + c * 8);
    }
}

bc7enc_compress_block_params parametrosBc7() {
    bc7enc_compress_block_params params;
    bc7enc_compress_block_params_init(&params);
    bc7enc_compress_block_params_init_linear_weights(&params); // normal não é cor: todo canal vale igual
    params.m_uber_level = 1;
    return params;
}

} // namespace

size_t tamanhoComprimido(int lado) {
    const size_t blocos = static_cast<size_t>((lado + LADO_BLOCO - 1) / LADO_BLOCO);
    return blocos * blocos * BYTES_BLOCO;
}

bool aceitaBc7() {
    GLint maior = 0, menor = 0, extensoes = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &maior);
    glGetIntegerv(GL_MINOR_VERSION, &menor);
    if (maior * 10 + menor >= 42) return true;
    glGetIntegerv(GL_NUM_EXTENSIONS, &extensoes);
    for (GLint i = 0; i < extensoes; ++i)
        if (!std::strcmp(reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(i))),
                         "GL_ARB_texture_compression_bptc"))
            return true;
    return false;
}

void comprimir(const uint8_t* pixels, int lado, int canais, uint8_t* saida) {
    const size_t blocos = static_cast<size_t>(lado / LADO_BLOCO);
    const size_t bytesPixel = static_cast<size_t>(canais);
    const size_t linhaBloco = LADO_BLOCO * bytesPixel, linhaImagem = static_cast<size_t>(lado) * bytesPixel;
    bc7enc_compress_block_init();
    const bc7enc_compress_block_params params = parametrosBc7();

    const auto comprimirBloco = [&](const uint8_t* bloco, uint8_t* destino) {
        if (canais == 4) bc7enc_compress_block(destino, bloco, &params);
        else comprimirBlocoBc5(bloco, destino);
    };
    // Boa parte do atlas é fundo vazio: comprime uma vez e copia.
    const uint8_t zeros[PIXELS_BLOCO * 4]{};
    uint8_t vazio[BYTES_BLOCO];
    comprimirBloco(zeros, vazio);

    std::atomic<size_t> proximaLinha{0};
    const auto trabalhar = [&] {
        uint8_t bloco[PIXELS_BLOCO * 4];
        for (size_t by; (by = proximaLinha++) < blocos;)
            for (size_t bx = 0; bx < blocos; ++bx) {
                const uint8_t* canto = pixels + by * LADO_BLOCO * linhaImagem + bx * linhaBloco;
                for (size_t y = 0; y < LADO_BLOCO; ++y) std::memcpy(bloco + y * linhaBloco, canto + y * linhaImagem, linhaBloco);
                uint8_t* destino = saida + (by * blocos + bx) * BYTES_BLOCO;
                if (std::memcmp(bloco, zeros, linhaBloco * LADO_BLOCO) == 0) std::memcpy(destino, vazio, BYTES_BLOCO);
                else comprimirBloco(bloco, destino);
            }
    };
    std::vector<std::jthread> equipe; // cada uma é esperada ao sair de escopo
    const unsigned nucleos = std::thread::hardware_concurrency();
    for (unsigned i = 0; i < std::max(nucleos, 2u) - 1; ++i) equipe.emplace_back(trabalhar);
}
