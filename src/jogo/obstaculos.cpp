#include "jogo/obstaculos.hpp"

#include <algorithm>
#include <span>

namespace {

void fixarTronco(Fisica& fisica, const Especie& especie, const Instancia& o) {
    constexpr float ENTERRADO = 0.5f, ALTURA = 5, RAIO_MINIMO = 0.08f;
    fisica.fixarTronco(o.lugar - glm::vec3(0, ENTERRADO, 0), std::max(especie.modelo.forma.raioTronco * o.escala, RAIO_MINIMO), ALTURA);
}

} // namespace

void Obstaculos::criarFormas(Fisica& fisica, const Cena& cena) {
    for (const auto& e : cena.especies)
        formas.push_back(e->colisao == Colisao::MALHA ? fisica.novaForma(e->modelo.solido.pontos, e->modelo.solido.indices) : SEM_FORMA);
}

void Obstaculos::atualizar(Fisica& fisica, const Cena& cena, int quantidade) {
    if (quantidade == quantidadeAtual) return;
    quantidadeAtual = quantidade;
    if (formas.empty()) criarFormas(fisica, cena);
    fisica.limpar();
    for (size_t k = 0; k < cena.especies.size(); ++k) {
        const Especie& e = *cena.especies[k];
        if (e.colisao == Colisao::NENHUMA) continue;
        for (const Instancia& o : std::span(e.instancias).first(cena.parcela(e, quantidade))) {
            if (e.colisao == Colisao::TRONCO) fixarTronco(fisica, e, o);
            else fisica.fixar(formas[k], o.lugar, o.giro, o.escala);
        }
    }
    fisica.prontos();
}
