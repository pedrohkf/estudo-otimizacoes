#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <thread>
#include <vector>
#include <bc7enc.h>
#include <glad/gl.h>

// Compressão que a GPU lê direto. A imagem é dividida em blocos de 4x4 pixels,
// e cada bloco vira 16 bytes: em RGBA seriam 64. Há perda, mas pequena.
//   BC7: 4 canais, boa qualidade.   BC5: 2 canais independentes.
constexpr GLenum BC7 = 0x8E8C, BC7_SRGB = 0x8E8D, BC5 = 0x8DBD; // o glad do GLFW não traz os dois primeiros
constexpr size_t BYTES_BLOCO = 16;

inline size_t tamanhoComprimido(int lado) {
    const size_t blocos = static_cast<size_t>((lado + 3) / 4);
    return blocos * blocos * BYTES_BLOCO;
}

// O BC7 é obrigatório só no OpenGL 4.2; em placas antigas depende da extensão.
inline bool aceitaBc7() {
    GLint maior = 0, menor = 0, n = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &maior);
    glGetIntegerv(GL_MINOR_VERSION, &menor);
    if (maior * 10 + menor >= 42) return true;
    glGetIntegerv(GL_NUM_EXTENSIONS, &n);
    for (GLint i = 0; i < n; ++i)
        if (!std::strcmp(reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(i))), "GL_ARB_texture_compression_bptc")) return true;
    return false;
}

// Um canal do BC5: guarda o maior e o menor valor do bloco, e cada pixel
// aponta para um dos 8 degraus entre eles.
inline void comprimirCanal(const uint8_t* valores, uint8_t* saida) {
    const auto [menor, maior] = std::minmax_element(valores, valores + 16);
    const int a = *maior, b = *menor;
    uint64_t indices = 0;
    if (a > b)
        for (int i = 0; i < 16; ++i) {
            const int degrau = (2 * (a - valores[i]) * 7 + (a - b)) / (2 * (a - b)); // 0 = maior, 7 = menor
            const uint64_t indice = degrau == 0 ? 0 : degrau == 7 ? 1 : static_cast<uint64_t>(degrau + 1);
            indices |= indice << (3 * i);
        }
    saida[0] = static_cast<uint8_t>(a);
    saida[1] = static_cast<uint8_t>(b);
    for (int i = 0; i < 6; ++i) saida[2 + i] = static_cast<uint8_t>(indices >> (8 * i));
}

// Comprime uma imagem quadrada de 4 canais (BC7) ou 2 canais (BC5), usando
// todos os núcleos menos um, para o computador não travar.
inline void comprimir(const uint8_t* pixels, int lado, int canais, uint8_t* saida) {
    const int blocos = lado / 4;
    std::atomic<int> proxima{0};
    const auto trabalhar = [&] {
        bc7enc_compress_block_params params;
        bc7enc_compress_block_params_init(&params);
        bc7enc_compress_block_params_init_linear_weights(&params); // normal não é cor: todo canal vale igual
        params.m_uber_level = 1;
        uint8_t bloco[64], vazio[BYTES_BLOCO];
        const uint8_t zeros[64]{};
        if (canais == 4) bc7enc_compress_block(vazio, zeros, &params);
        else std::memset(vazio, 0, sizeof vazio);
        const size_t linha = static_cast<size_t>(4 * canais);
        for (int by; (by = proxima++) < blocos;)
            for (int bx = 0; bx < blocos; ++bx) {
                for (int y = 0; y < 4; ++y)
                    std::memcpy(bloco + static_cast<size_t>(y) * linha, pixels + (static_cast<size_t>(by * 4 + y) * static_cast<size_t>(lado) + static_cast<size_t>(bx * 4)) * static_cast<size_t>(canais), linha);
                uint8_t* destino = saida + (static_cast<size_t>(by) * static_cast<size_t>(blocos) + static_cast<size_t>(bx)) * BYTES_BLOCO;
                if (!std::memcmp(bloco, zeros, linha * 4)) { // boa parte do atlas é fundo vazio
                    std::memcpy(destino, vazio, BYTES_BLOCO);
                } else if (canais == 4) {
                    bc7enc_compress_block(destino, bloco, &params);
                } else {
                    for (int c = 0; c < 2; ++c) {
                        uint8_t canal[16];
                        for (int i = 0; i < 16; ++i) canal[i] = bloco[i * 2 + c];
                        comprimirCanal(canal, destino + c * 8);
                    }
                }
            }
    };
    bc7enc_compress_block_init();
    std::vector<std::thread> equipe(std::max(1u, std::thread::hardware_concurrency() > 1 ? std::thread::hardware_concurrency() - 1 : 1u));
    for (std::thread& t : equipe) t = std::thread(trabalhar);
    for (std::thread& t : equipe) t.join();
}
