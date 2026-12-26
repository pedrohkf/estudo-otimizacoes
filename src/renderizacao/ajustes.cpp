#include "renderizacao/ajustes.hpp"

#include <algorithm>
#include <cmath>

int resolucaoPara60Fps(int atual, double fps, double gpuMs) {
    constexpr double ALVO_MS = 13.5, APERTADO_MS = 15.0, FOLGADO_MS = 11.0;
    constexpr int DEGRAU = 5; // em pontos percentuais
    if (gpuMs <= 0) return atual;
    if (gpuMs > APERTADO_MS && fps < 58) {
        // O custo acompanha a área, que é o quadrado da escala.
        const int ideal = static_cast<int>(atual * std::sqrt(ALVO_MS / gpuMs)) / DEGRAU * DEGRAU;
        return std::clamp(ideal, RESOLUCAO_MINIMA, atual);
    }
    if (gpuMs < FOLGADO_MS) return std::min(atual + DEGRAU, RESOLUCAO_MAXIMA);
    return atual;
}
