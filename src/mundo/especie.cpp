#include "mundo/especie.hpp"

#include <glm/gtc/matrix_transform.hpp>

Especie::Especie(const Receita& receita, ModoAtlas modoAtlas) : nome(receita.nome), instancias(receita.lugares), colisao(receita.colisao) {
    if (!receita.soFoto) modelo = Modelo(receita.arquivo, receita.opcoes);
    if (receita.impostor) {
        const auto pedirModelo = [&]() -> const Modelo& {
            if (receita.soFoto) modelo = Modelo(receita.arquivo, receita.opcoes);
            return modelo;
        };
        atlas = std::make_unique<Atlas>(pedirModelo, receita.arquivo, receita.opcoes, receita.atlas, modoAtlas);
        if (receita.soFoto) modelo = Modelo(); // já fotografado: devolve a memória da GPU
        regra.centro = atlas->enquadramento.centro;
        regra.raio = atlas->enquadramento.raio;
    } else {
        regra.centro = modelo.forma.centro() + modelo.forma.apoio();
        regra.raio = modelo.forma.raio;
    }
    regra.cresceComEscala = receita.distancia <= 0;
    regra.distancia3d = regra.cresceComEscala ? receita.tamanhos * 2 * regra.raio : receita.distancia;
    regra.distanciaCompleta = modelo.simplificada.partes.empty() ? 0 : receita.distanciaCompleta;
    regra.temImpostor = atlas != nullptr;
    regra.soImpostor = receita.soFoto;

    for (const Parte& p : modelo.completa.partes) bufferCompletos.ligarA(p.vao);
    for (const Parte& p : modelo.simplificada.partes) bufferSimplificados.ligarA(p.vao);
    bufferImpostores.ligarA(vaoImpostor);
}

void Especie::selecionar(size_t quantidade, const Observador& observador) {
    ::selecionar(std::span(instancias).first(quantidade), regra, observador, selecao);
}

size_t Especie::triangulos() const {
    constexpr size_t POR_IMPOSTOR = 2;
    return modelo.completa.triangulos * selecao.completos.size() + modelo.simplificada.triangulos * selecao.simplificados.size() +
           POR_IMPOSTOR * selecao.impostores.size();
}

int Especie::chamadas() const {
    size_t n = 0;
    if (!selecao.completos.empty()) n += modelo.completa.partes.size();
    if (!selecao.simplificados.empty()) n += modelo.simplificada.partes.size();
    if (!selecao.impostores.empty()) ++n;
    return static_cast<int>(n);
}

void Especie::desenhar3d(const Programa& programa, bool msaa) const {
    if (em3d() == 0) return;
    programa.enviar("uModelo", glm::translate(glm::mat4(1.0f), modelo.forma.apoio()));
    const auto desenhar = [&](const Malha& malha, const std::vector<Instancia>& lista, const BufferInstancias& buffer) {
        if (lista.empty()) return;
        buffer.enviar(lista);
        malha.desenhar(programa, static_cast<int>(lista.size()), msaa);
    };
    desenhar(modelo.completa, selecao.completos, bufferCompletos);
    desenhar(modelo.simplificada, selecao.simplificados, bufferSimplificados);
}

// Cada objeto vira 2 triângulos, com as fotos do atlas.
void Especie::desenharImpostores(const Programa& programa) const {
    if (selecao.impostores.empty()) return;
    constexpr float FOLGA = 1.02f; // o recorte não pode comer a borda da foto
    bufferImpostores.enviar(selecao.impostores);
    programa.enviar("uNatural", atlas->natural ? 1 : 0);
    programa.enviar("uCentro", atlas->enquadramento.centro);
    programa.enviar("uRaio", atlas->enquadramento.raio);
    programa.enviar("uCaixa", atlas->caixa * FOLGA);
    programa.enviar("uGrade", static_cast<float>(atlas->medidas.grade));
    programa.enviar("uPixelsFoto", static_cast<float>(atlas->medidas.foto));
    programa.enviarTextura("uCor", 0, atlas->texturas[COR].id());
    programa.enviarTextura("uNormalProfundidade", 1, atlas->texturas[NORMAL_PROFUNDIDADE].id());
    programa.enviarTextura("uRugMetal", 2, atlas->texturas[RUGOSIDADE_METAL].id());
    glBindVertexArray(vaoImpostor.id());
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(selecao.impostores.size()));
}
