#pragma once
#include <cstdint>
#include <span>
#include <string>
#include <vector>

// Formato do arquivo .atlas: este cabeçalho e, depois, as texturas já
// comprimidas para a GPU, cada uma com as suas versões menores (mipmaps).
struct CabecalhoAtlas {
    char marca[8] = {'I', 'M', 'P', 'A', 'T', 'L', 'A', 'S'};
    uint32_t versao = 5; // aumente ao mudar a geração das fotos, a compressão ou este formato
    uint32_t grade = 0, foto = 0;
    float centro[3]{}, raio = 0, caixa[2]{};
    uint32_t reservado = 0;
    uint64_t origem = 0; // identifica o .glb e os shaders que geraram as fotos
};
static_assert(sizeof(CabecalhoAtlas) == 56);

// Resumo de um conteúdo em 64 bits (FNV-1a, em blocos de 8 bytes). Se um byte
// mudar, o número muda.
constexpr uint64_t RESUMO_VAZIO = 14695981039346656037ull;
uint64_t resumir(std::span<const char> dados, uint64_t resumo = RESUMO_VAZIO);

// Vazio se não existir ou não der para ler.
std::vector<char> lerArquivo(const std::string& caminho);

// Grava em um arquivo temporário e só então troca o nome. Se o programa for
// interrompido no meio, não sobra um atlas pela metade.
bool gravarArquivo(const std::string& caminho, const std::vector<char>& dados);
