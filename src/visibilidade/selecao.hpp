#pragma once
#include <limits>
#include <span>
#include <vector>

#include <glm/glm.hpp>

#include "graficos/instancia.hpp"
#include "visibilidade/frustum.hpp"

// Decide o que desenhar, e com que nível de detalhe. São só contas: nada aqui
// usa o OpenGL, então dá para testar sem abrir janela.

enum class Modo { AUTOMATICO, TRES_D, IMPOSTOR };

// O que muda de uma espécie para outra. Distâncias em metros.
struct RegraDetalhe {
    glm::vec3 centro{0}; // da esfera que envolve o objeto, em relação ao ponto de apoio
    float raio = 0;
    float distancia3d = 0;       // até onde é 3D
    bool cresceComEscala = true; // objeto maior continua 3D até mais longe
    float distanciaCompleta = 0; // até onde usa todos os triângulos; 0 = não há versão simplificada
    bool temImpostor = false;    // se não, some aos poucos
    bool soImpostor = false;     // nunca vira 3D, e a névoa não esconde

    float limite3d(float escala, float alcance) const { return distancia3d * alcance * (cresceComEscala ? escala : 1.0f); }
};

// De onde e como se olha.
struct Observador {
    Frustum frustum;
    glm::vec3 posicao;
    Modo modo = Modo::AUTOMATICO;
    float alcance = 1; // multiplica as distâncias das regras
    bool descartarForaDaTela = true;
    float distanciaMaxima = std::numeric_limits<float>::infinity(); // depois disto, a névoa esconde tudo
};

// Quanto de cada versão aparece. Na troca, um objeto está em duas. São os
// valores de Instancia::mistura; ausente quer dizer que não desenha.
struct NivelDetalhe {
    static constexpr float AUSENTE = -2;
    float completo = AUSENTE, simplificado = AUSENTE, impostor = AUSENTE;

    bool visivel() const { return completo != AUSENTE || simplificado != AUSENTE || impostor != AUSENTE; }
};
NivelDetalhe escolherNivel(const RegraDetalhe& regra, const Observador& observador, float distancia, float escala);

// O que vai ser desenhado neste quadro, do mais perto para o mais longe.
struct Selecao {
    std::vector<Instancia> completos, simplificados, impostores;
    int visiveis = 0;
};
// Reaproveita a memória da seleção anterior.
void selecionar(std::span<const Instancia> instancias, const RegraDetalhe& regra, const Observador& observador, Selecao& selecao);
