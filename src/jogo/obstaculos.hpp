#pragma once
#include <vector>

#include "jogo/fisica.hpp"
#include "mundo/cena.hpp"

// Dá corpo aos troncos e pedras que estão aparecendo.
class Obstaculos {
public:
    // Só refaz se a quantidade de objetos mudou.
    void atualizar(Fisica& fisica, const Cena& cena, int quantidade);

private:
    static constexpr int SEM_FORMA = -1;
    int quantidadeAtual = -1;
    std::vector<int> formas; // na física, uma por espécie

    void criarFormas(Fisica& fisica, const Cena& cena);
};
