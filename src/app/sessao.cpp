#include "app/sessao.hpp"

#include <algorithm>

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "interface/painel.hpp"

namespace {

constexpr int CADEIRAS_NO_INICIO = 300;

Estado estadoInicial(const Opcoes& opcoes, const Cena& cena) {
    Estado e;
    e.camera = opcoes.camera;
    e.olhar = opcoes.olhar;
    e.quantidade = opcoes.quantidade.value_or(opcoes.cenario == Cenario::CADEIRAS ? CADEIRAS_NO_INICIO : cena.total());
    e.ajustes = opcoes.ajustes;
    e.atlas.aberta = opcoes.canalAtlas.has_value();
    e.atlas.canal = opcoes.canalAtlas.value_or(0);
    return e;
}

} // namespace

Sessao::Sessao(GLFWwindow* alvo, const Opcoes& opcoes, Cena& cenario, Renderizador& desenhista)
    : janela(alvo),
      cena(cenario),
      renderizador(desenhista),
      estado(estadoInicial(opcoes, cenario)),
      jogador(cenario.terreno, opcoes.inicio, opcoes.olhar),
      entrada(alvo, estado),
      imgui(alvo),
      instanteAnterior(glfwGetTime()),
      inicioMedida(instanteAnterior) {}

void Sessao::jogar() {
    bool vsyncAtual = !estado.vsync; // força aplicar no primeiro quadro
    while (!glfwWindowShouldClose(janela)) {
        if (vsyncAtual != estado.vsync) {
            vsyncAtual = estado.vsync;
            glfwSwapInterval(vsyncAtual ? 1 : 0);
        }
        glm::ivec2 tamanho;
        glfwGetFramebufferSize(janela, &tamanho.x, &tamanho.y);
        avancar(tamanho);
        glfwSwapBuffers(janela);
    }
}

void Sessao::avancar(glm::ivec2 tamanho) {
    const float dt = medirIntervalo();
    glfwPollEvents();
    imgui.comecarQuadro();
    simular(dt);
    desenharPaineis();
    imgui.terminarQuadro();
    metricas.tamanho = tamanho;
    if (tamanho.x > 0 && tamanho.y > 0) { // minimizada, não há onde desenhar
        desenharCena(tamanho);
        imgui.desenhar();
    }
    ++quadros;
    atualizarMetricas();
}

float Sessao::medirIntervalo() {
    constexpr double MAXIMO = 0.1; // depois de uma travada, o jogo não dá um salto
    const double agora = glfwGetTime();
    const double decorrido = agora - instanteAnterior;
    instanteAnterior = agora;
    if (!primeiroQuadro) metricas.registrar(static_cast<float>(decorrido * 1000));
    primeiroQuadro = false;
    return static_cast<float>(std::min(decorrido, MAXIMO));
}

void Sessao::simular(float dt) {
    obstaculos.atualizar(jogador.fisica, cena, estado.quantidade);
    if (estado.olhar == Olhar::LIVRE) entrada.voar(estado.camera, dt);
    jogador.olhar = estado.olhar;
    jogador.atualizar(dt, entrada.lerControles(), estado.camera);
}

void Sessao::desenharPaineis() {
    desenharPainelJogador(jogador);
    estado.olhar = jogador.olhar; // o painel também troca a câmera
    desenharPainelCena({estado.quantidade, estado.ajustes, estado.vsync, estado.atlas.aberta}, metricas, cena);
    estado.atlas.desenhar(cena.especies, estado.camera.posicao);
}

void Sessao::desenharCena(glm::ivec2 tamanho) {
    const double inicio = glfwGetTime();
    const Figura figura{.pes = jogador.fisica.pes(), .giro = jogador.giro(), .visivel = estado.olhar != Olhar::PRIMEIRA};
    gpu.comecar();
    renderizador.desenhar(cena, estado.camera, tamanho, estado.quantidade, estado.ajustes, figura);
    gpu.terminar();
    somaCpu += glfwGetTime() - inicio;
}

void Sessao::atualizarMetricas() {
    constexpr double INTERVALO = 0.25; // segundos; mais rápido, os números ficam ilegíveis
    const double agora = glfwGetTime(), decorrido = agora - inicioMedida;
    if (decorrido < INTERVALO) return;
    metricas.fps = quadros / decorrido;
    metricas.msQuadro = 1000 * decorrido / quadros;
    metricas.msCpu = 1000 * somaCpu / quadros;
    metricas.msGpu = gpu.ms();
    if (estado.ajustes.resolucaoAuto) estado.ajustes.resolucao = resolucaoPara60Fps(estado.ajustes.resolucao, metricas.fps, metricas.msGpu);
    quadros = 0;
    somaCpu = 0;
    inicioMedida = agora;
}
