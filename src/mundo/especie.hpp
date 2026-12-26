#pragma once
#include <memory>
#include <span>
#include <string>
#include <vector>

#include "graficos/buffer_instancias.hpp"
#include "graficos/modelo.hpp"
#include "impostor/atlas.hpp"
#include "visibilidade/selecao.hpp"

enum class Colisao { NENHUMA, TRONCO, MALHA };

// Como um modelo entra na cena.
struct Receita {
    std::string nome, arquivo;
    OpcoesModelo opcoes{};
    bool impostor = true;        // longe vira foto; se não, some aos poucos
    float distancia = 0;         // até onde é 3D, em metros; 0 = pelo tamanho do objeto
    float tamanhos = 3.5f;       // nesse caso, quantas vezes o tamanho dele
    float distanciaCompleta = 0; // até onde usa todos os galhos, em metros
    MedidasAtlas atlas{};
    bool soFoto = false; // nunca chega perto: nem carrega o 3D
    Colisao colisao = Colisao::NENHUMA;
    std::vector<Instancia> lugares{};
};

// Um modelo carregado, com as suas fotos e todas as cópias dele.
class Especie {
public:
    Especie(const Receita& receita, ModoAtlas modoAtlas);

    std::string nome;
    Modelo modelo;                // vazio se soFoto
    std::unique_ptr<Atlas> atlas; // vazio se a espécie some em vez de virar impostor
    std::vector<Instancia> instancias;
    RegraDetalhe regra;
    Colisao colisao;
    Selecao selecao; // o que aparece neste quadro

    void selecionar(size_t quantidade, const Observador& observador);

    size_t em3d() const { return selecao.completos.size() + selecao.simplificados.size(); }
    size_t triangulos() const;
    int chamadas() const;

    // Mandam as instâncias para a GPU e desenham todas. Sem nada a mostrar, não fazem nada.
    void desenhar3d(const Programa& programa, bool msaa) const;
    void desenharImpostores(const Programa& programa) const;

private:
    BufferInstancias bufferCompletos, bufferSimplificados, bufferImpostores;
    ArranjoVertices vaoImpostor = ArranjoVertices::criar();
};
