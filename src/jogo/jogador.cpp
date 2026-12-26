#include "jogo/jogador.hpp"

#include <algorithm>
#include <cmath>

#include <glm/gtc/constants.hpp>

#include "mundo/personagem.hpp"

Jogador::Jogador(const Terreno& relevo, glm::vec2 inicio, Olhar olharInicial)
    : fisica(relevo, inicio), olhar(olharInicial), terreno(relevo) {}

void Jogador::atualizar(float dt, const Controles& controles, Camera& camera) {
    Comando comando; // com a câmera livre, o personagem fica parado
    if (olhar != Olhar::LIVRE) comando = interpretar(controles, camera);
    if (glm::length(comando.direcao) > 0.01f) virar(comando.direcao, dt);
    fisica.avancar(dt, comando);
    posicionar(camera, dt);
}

Comando Jogador::interpretar(const Controles& controles, const Camera& camera) const {
    const float yaw = glm::radians(camera.yaw);
    const glm::vec2 frente(std::cos(yaw), std::sin(yaw)), direita(-frente.y, frente.x);
    Comando comando{.direcao = frente * controles.frente + direita * controles.lado, .correr = controles.correr, .pular = controles.pular};
    if (glm::length(comando.direcao) > 1) comando.direcao = glm::normalize(comando.direcao); // na diagonal não corre mais
    return comando;
}

void Jogador::virar(glm::vec2 direcao, float dt) {
    const float alvo = std::atan2(-direcao.x, -direcao.y);
    const float falta = std::remainder(alvo - giroAtual, glm::two_pi<float>()); // pelo lado mais curto
    giroAtual += falta * (1 - std::exp(-14 * dt));
}

void Jogador::posicionar(Camera& camera, float dt) {
    if (olhar == Olhar::LIVRE) return;
    const glm::vec3 olhos = fisica.pes() + glm::vec3(0, personagem::OLHOS, 0);
    if (olhar == Olhar::PRIMEIRA) {
        camera.posicao = olhos;
        return;
    }
    // Se houver um morro no caminho, a câmera chega mais perto na hora e
    // volta devagar, para a imagem não dar trancos.
    constexpr float FOLGA = 0.3f, MINIMA = 0.4f, VOLTA = 5; // VOLTA em m/s
    const float livre = std::max(fisica.distanciaLivre(olhos, -camera.frente(), AFASTAMENTO + FOLGA) - FOLGA, MINIMA);
    distanciaCamera = std::min(livre, distanciaCamera + VOLTA * dt);
    camera.posicao = olhos - camera.frente() * distanciaCamera;
    camera.posicao.y = std::max(camera.posicao.y, terreno.altura(camera.posicao.x, camera.posicao.z) + 0.2f);
}
