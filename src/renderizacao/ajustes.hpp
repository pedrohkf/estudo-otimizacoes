#pragma once
#include "visibilidade/selecao.hpp"

// O que o jogador pode mudar na imagem.
struct Ajustes {
    Modo modo = Modo::AUTOMATICO;
    float alcance = 1;    // multiplica a distância em que cada espécie deixa de ser 3D
    bool descarte = true; // não desenhar o que está fora da tela
    bool realce = false;  // pinta os impostores
    int msaa = 2;         // pontos por pixel: 0, 2 ou 4
    bool fxaa = false;
    int resolucao = 100;       // % da largura e da altura; menos pixels, mais FPS
    bool resolucaoAuto = true; // na janela, muda a resolução para manter 60 FPS
};

constexpr int RESOLUCAO_MINIMA = 50, RESOLUCAO_MAXIMA = 100;

// Baixa a resolução quando a GPU não alcança 60 FPS e sobe quando há folga. Entre
// os dois limites não mexe, para a imagem não ficar mudando à toa.
int resolucaoPara60Fps(int atual, double fps, double gpuMs);
