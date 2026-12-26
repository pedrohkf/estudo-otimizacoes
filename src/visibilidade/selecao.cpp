#include "visibilidade/selecao.hpp"

#include <algorithm>
#include <cmath>

namespace {

// A troca acontece aos poucos, nesta fração da distância.
constexpr float FAIXA_DA_TROCA = 0.2f;

// 1 até o limite, caindo até 0 no fim da faixa.
float presenca(float distancia, float limite) {
    return glm::clamp(1 - (distancia - limite) / (limite * FAIXA_DA_TROCA), 0.0f, 1.0f);
}

glm::vec3 centroNoMundo(const Instancia& o, glm::vec3 centro) {
    const float c = std::cos(o.giro), s = std::sin(o.giro);
    const glm::vec3 girado(c * centro.x + s * centro.z, centro.y, c * centro.z - s * centro.x);
    return girado * o.escala + o.lugar;
}

float parteEm3d(const RegraDetalhe& regra, const Observador& observador, float distancia, float limite) {
    if (regra.soImpostor) return 0;
    if (observador.modo == Modo::TRES_D) return 1;
    if (observador.modo == Modo::IMPOSTOR && regra.temImpostor) return 0;
    return presenca(distancia, limite);
}

void acrescentar(std::vector<Instancia>& lista, Instancia instancia, float mistura) {
    if (mistura == NivelDetalhe::AUSENTE) return;
    instancia.mistura = mistura;
    lista.push_back(instancia);
}

// O que fica escondido atrás dos mais próximos nem é calculado.
void ordenarPorDistancia(std::vector<Instancia>& lista, glm::vec3 camera) {
    std::sort(lista.begin(), lista.end(), [&](const Instancia& x, const Instancia& y) {
        const glm::vec3 p = x.lugar - camera, q = y.lugar - camera;
        return glm::dot(p, p) < glm::dot(q, q);
    });
}

} // namespace

NivelDetalhe escolherNivel(const RegraDetalhe& regra, const Observador& observador, float distancia, float escala) {
    const float limite = regra.limite3d(escala, observador.alcance);
    const float em3d = parteEm3d(regra, observador, distancia, limite);

    // Entre o completo e a foto: a versão com menos galhos. O descarte de
    // pixels é igual ao da foto, então as trocas não podem coincidir.
    float inteiro = 1;
    if (regra.distanciaCompleta > 0 && observador.modo == Modo::AUTOMATICO)
        inteiro = presenca(distancia, std::min(regra.distanciaCompleta * observador.alcance, limite * 0.8f));

    NivelDetalhe nivel;
    if (em3d > 0 && inteiro > 0) nivel.completo = std::min(em3d, inteiro);
    if (em3d > 0 && inteiro < 1) nivel.simplificado = inteiro > 0 ? -inteiro : em3d; // negativo: ocupa o que a completa deixa
    if (em3d < 1 && regra.temImpostor) nivel.impostor = em3d;
    return nivel;
}

void selecionar(std::span<const Instancia> instancias, const RegraDetalhe& regra, const Observador& observador, Selecao& selecao) {
    selecao.completos.clear();
    selecao.simplificados.clear();
    selecao.impostores.clear();
    selecao.visiveis = 0;
    for (const Instancia& o : instancias) {
        const glm::vec3 centro = centroNoMundo(o, regra.centro);
        const float raio = regra.raio * o.escala;
        if (observador.descartarForaDaTela && !observador.frustum.toca(centro, raio)) continue;
        const float distancia = glm::distance(centro, observador.posicao);
        if (!regra.soImpostor && distancia - raio > observador.distanciaMaxima) continue;

        const NivelDetalhe nivel = escolherNivel(regra, observador, distancia, o.escala);
        acrescentar(selecao.completos, o, nivel.completo);
        acrescentar(selecao.simplificados, o, nivel.simplificado);
        acrescentar(selecao.impostores, o, nivel.impostor);
        selecao.visiveis += nivel.visivel();
    }
    ordenarPorDistancia(selecao.completos, observador.posicao);
    ordenarPorDistancia(selecao.simplificados, observador.posicao);
    ordenarPorDistancia(selecao.impostores, observador.posicao);
}
