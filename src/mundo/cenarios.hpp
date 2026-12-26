#pragma once
#include <string>
#include <vector>

#include "mundo/especie.hpp"
#include "mundo/terreno.hpp"

// O que existe em cada cenário e onde fica cada coisa.
enum class Cenario { FLORESTA, CADEIRAS, VITRINE };

// Até onde a cadeira é 3D, em metros.
constexpr float ALCANCE_CADEIRA = 6.0f;

// Milhares de cópias de um modelo só, para medir.
std::vector<Receita> criarCadeiras(const Terreno& terreno, const std::string& arquivo);
// Mata fechada de pinheiros. Sorteada, mas sempre igual.
std::vector<Receita> criarFloresta(const Terreno& terreno);
// Um exemplar de cada modelo, em fila, para conferir.
std::vector<Receita> criarVitrine(const Terreno& terreno);
