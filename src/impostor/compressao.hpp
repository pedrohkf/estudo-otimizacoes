#pragma once
#include <cstddef>
#include <cstdint>

#include <glad/gl.h>

// Compressão que a GPU lê direto. A imagem é dividida em blocos de 4x4 pixels,
// e cada bloco vira 16 bytes: em RGBA seriam 64. Há perda, mas pequena.
//   BC7: 4 canais, boa qualidade.   BC5: 2 canais independentes.
constexpr GLenum BC7 = 0x8E8C, BC7_SRGB = 0x8E8D, BC5 = 0x8DBD; // o glad do GLFW não traz os dois primeiros

// Em bytes, de uma imagem quadrada.
size_t tamanhoComprimido(int lado);

// O BC7 é obrigatório só no OpenGL 4.2; em placas antigas depende da extensão.
bool aceitaBc7();

// Comprime uma imagem quadrada de 4 canais (BC7) ou 2 canais (BC5), usando
// todos os núcleos menos um, para o computador não travar.
void comprimir(const uint8_t* pixels, int lado, int canais, uint8_t* saida);
