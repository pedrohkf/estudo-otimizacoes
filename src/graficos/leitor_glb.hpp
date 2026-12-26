#pragma once
#include <string>
#include <vector>

#include "graficos/dados_modelo.hpp"
#include "graficos/texturas_modelo.hpp"

// Lê um .glb e devolve uma malha por material. As texturas já vão para a GPU.
std::vector<Grupo> lerGlb(const std::string& caminho, const OpcoesModelo& opcoes, TexturasModelo& texturas);
