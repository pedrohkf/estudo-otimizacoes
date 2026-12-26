#pragma once
#include "interface/metricas.hpp"
#include "jogo/jogador.hpp"
#include "mundo/cena.hpp"
#include "renderizacao/ajustes.hpp"

// De 1 vai para 100, 200, 300... e volta, sempre em múltiplos de 100.
int somarPasso(int quantidade, int sentido);

// O que o painel da cena mostra e deixa mudar.
struct ControlesPainel {
    int& quantidade;
    Ajustes& ajustes;
    bool& vsync;
    bool& verAtlas;
};
void desenharPainelCena(const ControlesPainel& controles, const Metricas& metricas, const Cena& cena);

void desenharPainelJogador(Jogador& jogador);
