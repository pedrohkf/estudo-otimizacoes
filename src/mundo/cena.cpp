#include "mundo/cena.hpp"

#include <algorithm>

Cena::Cena(const std::vector<Receita>& receitas, ModoAtlas modoAtlas, const Terreno& relevo, bool ehMata) : terreno(relevo), mata(ehMata) {
    for (const Receita& r : receitas) especies.push_back(std::make_unique<Especie>(r, modoAtlas));
}

size_t Cena::parcela(const Especie& especie, int quantidade) const {
    const size_t existentes = especie.instancias.size();
    if (especie.regra.soImpostor) return existentes; // a paisagem aparece sempre
    const size_t todos = static_cast<size_t>(std::max(total(), 1));
    return std::min(existentes, (existentes * static_cast<size_t>(quantidade) + todos - 1) / todos);
}

void Cena::selecionar(int quantidade, const Observador& observador) {
    for (const auto& e : especies) e->selecionar(parcela(*e, quantidade), observador);
}

int Cena::total() const {
    return static_cast<int>(somar([](const Especie& e) { return e.instancias.size(); }));
}
int Cena::visiveis() const {
    return somar([](const Especie& e) { return e.selecao.visiveis; });
}
int Cena::em3d() const {
    return static_cast<int>(somar([](const Especie& e) { return e.em3d(); }));
}
int Cena::impostores() const {
    return static_cast<int>(somar([](const Especie& e) { return e.selecao.impostores.size(); }));
}
size_t Cena::triangulos() const {
    return somar([](const Especie& e) { return e.triangulos(); }) + terreno.triangulos();
}
int Cena::chamadas() const {
    return somar([](const Especie& e) { return e.chamadas(); }) + 1; // + chão
}
