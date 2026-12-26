#pragma once
#include <array>
#include <string>
#include <vector>

#include "graficos/recurso_gl.hpp"

// Mede quanto tempo a GPU gastou de verdade. O resultado só fica pronto alguns
// quadros depois, então usamos várias consultas em rodízio para nunca esperar.
class MedidorGpu {
public:
    void comecar();
    void terminar();
    double ms() const { return ultimoMs; }

private:
    struct Medida {
        Consulta consulta = Consulta::criar();
        bool pendente = false;
    };
    std::array<Medida, 4> medidas;
    size_t atual = 0;
    bool medindo = false;
    double ultimoMs = 0;
};

// Separa o custo de um quadro por etapa. Guarda um carimbo de tempo da GPU no
// fim de cada uma, e ler() espera todos ficarem prontos.
class CronometroEtapas {
public:
    struct Etapa {
        std::string nome;
        double ms;
    };

    void comecar();
    void marcar(const std::string& nome);
    std::vector<Etapa> ler();

private:
    struct Marca {
        std::string nome;
        Consulta consulta;
    };
    std::vector<Marca> marcas;
};
