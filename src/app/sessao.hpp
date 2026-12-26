#pragma once
#include "app/entrada.hpp"
#include "app/opcoes.hpp"
#include "graficos/medidor_gpu.hpp"
#include "interface/contexto_imgui.hpp"
#include "interface/metricas.hpp"
#include "jogo/jogador.hpp"
#include "jogo/obstaculos.hpp"
#include "mundo/cena.hpp"
#include "renderizacao/renderizador.hpp"

struct GLFWwindow;

// O jogo rodando: a cada quadro lê a entrada, avança a física e desenha.
class Sessao {
public:
    Sessao(GLFWwindow* janela, const Opcoes& opcoes, Cena& cena, Renderizador& renderizador);

    // Um quadro inteiro, menos mostrar na tela.
    void avancar(glm::ivec2 tamanho);
    // Até o jogador fechar a janela.
    void jogar();

private:
    GLFWwindow* janela;
    Cena& cena;
    Renderizador& renderizador;
    Estado estado;
    Jogador jogador;
    Obstaculos obstaculos;
    Entrada entrada;
    ContextoImgui imgui; // depois da entrada, para não perder os callbacks dela

    MedidorGpu gpu;
    Metricas metricas;
    bool primeiroQuadro = true;
    double instanteAnterior;
    // Acumulado desde a última atualização dos números do painel.
    double inicioMedida, somaCpu = 0;
    int quadros = 0;

    float medirIntervalo();
    void simular(float dt);
    void desenharPaineis();
    void desenharCena(glm::ivec2 tamanho);
    void atualizarMetricas();
};
