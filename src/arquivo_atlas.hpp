#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include <glm/glm.hpp>

// Formato do arquivo .atlas: este cabeçalho e, depois, as texturas já
// comprimidas para a GPU, cada uma com as suas versões menores (mipmaps).
struct CabecalhoAtlas {
    char marca[8] = {'I', 'M', 'P', 'A', 'T', 'L', 'A', 'S'};
    uint32_t versao = 5; // aumente ao mudar a geração em atlas.hpp ou este formato
    uint32_t grade = 0, foto = 0;
    float centro[3]{}, raio = 0, caixa[2]{};
    uint32_t reservado = 0;
    uint64_t origem = 0; // identifica o .glb e os shaders que geraram as fotos
};
static_assert(sizeof(CabecalhoAtlas) == 56);

// Resumo de um conteúdo em 64 bits (FNV-1a, em blocos de 8 bytes). Se um byte
// mudar, o número muda.
inline uint64_t resumir(const char* dados, size_t n, uint64_t h) {
    constexpr uint64_t primo = 1099511628211ull;
    for (; n >= 8; dados += 8, n -= 8) {
        uint64_t bloco;
        std::memcpy(&bloco, dados, 8);
        h = (h ^ bloco) * primo;
        h ^= h >> 32;
    }
    for (; n; ++dados, --n) h = (h ^ static_cast<unsigned char>(*dados)) * primo;
    return h;
}

inline std::vector<char> lerTudo(const std::string& caminho) {
    std::ifstream f(caminho, std::ios::binary | std::ios::ate);
    if (!f) return {};
    std::vector<char> v(static_cast<size_t>(f.tellg()));
    f.seekg(0);
    f.read(v.data(), static_cast<std::streamsize>(v.size()));
    return f ? v : std::vector<char>{};
}

// Grava em um arquivo temporário e só então troca o nome. Se o programa for
// interrompido no meio, não sobra um atlas pela metade.
inline bool gravarTudo(const std::string& caminho, const std::vector<char>& dados) {
    const std::string temporario = caminho + ".tmp";
    std::error_code erro;
    {
        std::ofstream f(temporario, std::ios::binary);
        f.write(dados.data(), static_cast<std::streamsize>(dados.size()));
        f.close();
        if (!f) {
            std::filesystem::remove(temporario, erro);
            return false;
        }
    }
    std::filesystem::rename(temporario, caminho, erro);
    return !erro;
}
