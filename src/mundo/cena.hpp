#pragma once
#include <memory>
#include <vector>

#include "mundo/especie.hpp"
#include "mundo/terreno.hpp"

// Tudo que existe no cenário, e o que dele aparece neste quadro.
class Cena {
public:
    static constexpr float FIM_DA_NEVOA = 110; // na mata, daqui em diante não se vê nada

    Cena(const std::vector<Receita>& receitas, ModoAtlas modoAtlas, const Terreno& terreno, bool ehMata);

    const Terreno& terreno;
    const bool mata; // névoa próxima, sol entre as copas e chão de folhas
    std::vector<std::unique_ptr<Especie>> especies;

    // Quantos objetos de uma espécie aparecem, para um total pedido.
    size_t parcela(const Especie& especie, int quantidade) const;
    void selecionar(int quantidade, const Observador& observador);

    int total() const;
    // Do último quadro:
    int visiveis() const;
    int em3d() const;
    int impostores() const;
    size_t triangulos() const;
    int chamadas() const;

    template <class Funcao>
    auto somar(Funcao&& valor) const {
        decltype(valor(*especies[0])) soma{};
        for (const auto& e : especies) soma += valor(*e);
        return soma;
    }
};
