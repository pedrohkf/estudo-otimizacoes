#include "impostor/arquivo_atlas.hpp"

#include <cstring>
#include <filesystem>
#include <fstream>

uint64_t resumir(std::span<const char> dados, uint64_t resumo) {
    constexpr uint64_t PRIMO = 1099511628211ull;
    for (; dados.size() >= sizeof(uint64_t); dados = dados.subspan(sizeof(uint64_t))) {
        uint64_t bloco;
        std::memcpy(&bloco, dados.data(), sizeof bloco);
        resumo = (resumo ^ bloco) * PRIMO;
        resumo ^= resumo >> 32;
    }
    for (const char byte : dados) resumo = (resumo ^ static_cast<unsigned char>(byte)) * PRIMO;
    return resumo;
}

std::vector<char> lerArquivo(const std::string& caminho) {
    std::ifstream arquivo(caminho, std::ios::binary | std::ios::ate);
    if (!arquivo) return {};
    std::vector<char> dados(static_cast<size_t>(arquivo.tellg()));
    arquivo.seekg(0);
    arquivo.read(dados.data(), static_cast<std::streamsize>(dados.size()));
    if (!arquivo) return {};
    return dados;
}

bool gravarArquivo(const std::string& caminho, const std::vector<char>& dados) {
    const std::string temporario = caminho + ".tmp";
    std::error_code erro;
    std::ofstream arquivo(temporario, std::ios::binary);
    arquivo.write(dados.data(), static_cast<std::streamsize>(dados.size()));
    arquivo.close();
    if (!arquivo) {
        std::filesystem::remove(temporario, erro);
        return false;
    }
    std::filesystem::rename(temporario, caminho, erro);
    return !erro;
}
