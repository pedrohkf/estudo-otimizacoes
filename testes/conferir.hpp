#pragma once
#include <cstdio>

// Conta as falhas e escreve uma linha por verificação.
class Relatorio {
public:
    void conferir(bool ok, const char* nome) {
        std::printf("%s  %s\n", ok ? "ok   " : "FALHA", nome);
        falhas += !ok;
    }
    void conferir(bool ok, const char* nome, const char* unidade, double valor) {
        std::printf("%s  %-52s %.3f %s\n", ok ? "ok   " : "FALHA", nome, valor, unidade);
        falhas += !ok;
    }
    // Para devolver no main.
    int terminar() const {
        if (falhas) std::printf("%d verificacoes falharam\n", falhas);
        else std::printf("tudo certo\n");
        return falhas ? 1 : 0;
    }

private:
    int falhas = 0;
};
