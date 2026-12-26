// Simula o personagem em várias situações, sem abrir janela.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "conferir.hpp"
#include "jogo/fisica.hpp"
#include "mundo/personagem.hpp"
#include "mundo/terreno.hpp"

namespace {

// Um pouco mais que um passo, para o arredondamento não pular nenhum.
constexpr float UM_PASSO = Fisica::PASSO * 1.0001f;

void simular(Fisica& f, float segundos, const Comando& c) {
    for (int n = static_cast<int>(std::round(segundos * 60)); n > 0; --n) f.avancar(UM_PASSO, c);
}

// O terreno da física é o mesmo da tela?
void fisicaIgualAoDesenho(Relatorio& r, const Terreno& vale) {
    const Fisica f(vale, {0, 3});
    float pior = 0;
    for (int n = 0; n < 5000; ++n) {
        const float x = -120 + static_cast<float>(n * 73 % 2400) * 0.1f + 0.03f,
                    z = -170 + static_cast<float>(n * 151 % 2400) * 0.1f + 0.07f;
        pior = std::max(pior, std::abs(100 - f.distanciaLivre({x, 100, z}, {0, -1, 0}, 200) - vale.altura(x, z)));
    }
    r.conferir(pior < 0.05f, "maior diferenca entre fisica e desenho", "m", pior);
}

void paradoNaoEscorrega(Relatorio& r, const Terreno& vale) {
    Fisica f(vale, {0, 3});
    const glm::vec3 antes = f.pes();
    simular(f, 5, {});
    r.conferir(f.apoio() == Fisica::Apoio::CHAO && glm::distance(antes, f.pes()) < 0.1f, "parado, nao escorrega", "m",
               glm::distance(antes, f.pes()));
}

void velocidades(Relatorio& r, const Terreno& reto) {
    for (const bool correr : {false, true}) {
        Fisica f(reto, {0, 3});
        simular(f, 1, {{0, -1}, correr, false});
        const float z = f.pes().z;
        simular(f, 2, {{0, -1}, correr, false});
        const float v = (z - f.pes().z) / 2;
        r.conferir(std::abs(v - (correr ? Fisica::CORRER : Fisica::ANDAR)) < 0.05f, correr ? "velocidade correndo" : "velocidade andando",
                   "m/s", v);
    }
}

// Pular: altura certa, e segurar o botão no ar não pula de novo.
void pulo(Relatorio& r, const Terreno& reto) {
    Fisica f(reto, {0, 3});
    simular(f, 0.5f, {});
    const float chao = f.pes().y;
    float topo = 0;
    f.avancar(UM_PASSO, {{0, 0}, false, true});
    for (int n = 0; n < 30; ++n) {
        f.avancar(UM_PASSO, {{0, 0}, false, true});
        topo = std::max(topo, f.pes().y - chao);
    }
    r.conferir(std::abs(topo - Fisica::PULO * Fisica::PULO / (2 * Fisica::GRAVIDADE)) < 0.12f, "altura do pulo", "m", topo);
    simular(f, 2, {});
    r.conferir(f.apoio() == Fisica::Apoio::CHAO && std::abs(f.pes().y - chao) < 0.03f, "volta ao chao depois do pulo", "m",
               f.pes().y - chao);
}

// A mesma corrida a 25 e a 240 FPS termina no mesmo lugar?
void mesmoResultadoEmQualquerFps(Relatorio& r, const Terreno& vale) {
    glm::vec3 fim[2];
    int k = 0;
    for (const int fps : {25, 240}) {
        Fisica f(vale, {0, 3});
        for (int n = 0; n < fps * 6; ++n) f.avancar(1.0f / static_cast<float>(fps), {{0.6f, -0.8f}, true, false});
        fim[k++] = f.pes();
    }
    r.conferir(glm::distance(fim[0], fim[1]) < 0.2f, "diferenca entre jogar a 25 e a 240 FPS", "m", glm::distance(fim[0], fim[1]));
}

// Correr contra as montanhas em 16 direções: ninguém sai do vale.
void ninguemSaiDoVale(Relatorio& r, const Terreno& vale) {
    float maisLonge = 0;
    for (int n = 0; n < 16; ++n) {
        const float a = glm::radians(22.5f * static_cast<float>(n));
        Fisica f(vale, {0, -50});
        simular(f, 45, {{std::cos(a), std::sin(a)}, true, n % 2 == 1});
        maisLonge = std::max({maisLonge, std::abs(f.pes().x), std::abs(f.pes().z + 50)});
    }
    r.conferir(maisLonge < 125, "mais longe que deu para chegar (borda em 127.5)", "m", maisLonge);
}

// Dois minutos correndo e pulando em zigue-zague pelos morros.
void corridaPelosMorros(Relatorio& r, const Terreno& vale) {
    Fisica f(vale, {0, 3});
    float fundo = 0, alto = 0;
    int ar = 0, ladeira = 0;
    constexpr int total = 7200;
    for (int n = 0; n < total; ++n) {
        const float a = static_cast<float>(n / 180) * 2.4f;
        f.avancar(UM_PASSO, {{std::cos(a), std::sin(a)}, true, n % 200 == 0});
        const float d = f.pes().y - vale.altura(f.pes().x, f.pes().z);
        fundo = std::min(fundo, d);
        alto = std::max(alto, d);
        ar += f.apoio() == Fisica::Apoio::AR;
        ladeira += f.apoio() == Fisica::Apoio::LADEIRA;
    }
    r.conferir(fundo > -0.1f, "maximo que afundou no chao", "m", -fundo);
    r.conferir(alto < 4, "maximo que ficou acima do chao", "m", alto);
    std::printf("       (no ar %.0f%% do tempo, escorregando %.0f%%)\n", 100.0 * ar / total, 100.0 * ladeira / total);
}

// Correr contra um tronco: para na casca, sem atravessar.
void troncoBarra(Relatorio& r, const Terreno& reto) {
    Fisica f(reto, {0, 3});
    f.fixarTronco({0, -0.5f, -2}, 0.4f, 4);
    f.prontos();
    simular(f, 3, {{0, -1}, true, false});
    r.conferir(std::abs(f.pes().z - (-2 + 0.4f + personagem::RAIO)) < 0.06f, "parou na casca do tronco (z esperado -1.3)", "m", f.pes().z);
}

// Uma pirâmide de malha, girada e ampliada 2x: barra o caminho de quem corre.
void pedraBarra(Relatorio& r, const Terreno& reto) {
    Fisica f(reto, {0, 3});
    const int forma = f.novaForma({{-1, 0, -1}, {1, 0, -1}, {1, 0, 1}, {-1, 0, 1}, {0, 4, 0}}, {0, 4, 1, 1, 4, 2, 2, 4, 3, 3, 4, 0});
    f.fixar(forma, {0, 0, -4}, 0.3f, 2);
    f.prontos();
    float entrou = 0; // quanto passou da parede para dentro; pode contornar, mas não atravessar
    for (int n = 0; n < 180; ++n) {
        f.avancar(UM_PASSO, {{0, -1}, true, false});
        const glm::vec3 d = f.pes() - glm::vec3(0, 0, -4);
        const float x = std::cos(0.3f) * d.x - std::sin(0.3f) * d.z, z = std::sin(0.3f) * d.x + std::cos(0.3f) * d.z;
        entrou = std::max(entrou, 2 * (1 - d.y / 8) - std::max(std::abs(x), std::abs(z)));
    }
    r.conferir(entrou < 0.02f && std::abs(f.pes().x) > 1, "contornou a pedra girada sem entrar nela", "m", entrou);
}

// Solto em cima da montanha, precisa escorregar para baixo.
void montanhaEscorrega(Relatorio& r, const Terreno& vale) {
    Fisica f(vale, {113, -50});
    const float antes = f.pes().y;
    simular(f, 6, {});
    r.conferir(f.pes().y < antes - 3, "desceu escorregando da montanha", "m", antes - f.pes().y);
}

} // namespace

int main() {
    const Terreno vale(false), reto(true);
    Relatorio relatorio;
    fisicaIgualAoDesenho(relatorio, vale);
    paradoNaoEscorrega(relatorio, vale);
    velocidades(relatorio, reto);
    pulo(relatorio, reto);
    mesmoResultadoEmQualquerFps(relatorio, vale);
    ninguemSaiDoVale(relatorio, vale);
    corridaPelosMorros(relatorio, vale);
    troncoBarra(relatorio, reto);
    pedraBarra(relatorio, reto);
    montanhaEscorrega(relatorio, vale);
    return relatorio.terminar();
}
