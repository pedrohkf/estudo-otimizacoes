#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include "atlas.hpp"
#include "modelo.hpp"

// O que vai para a GPU por objeto. mistura: 1 = todo 3D, 0 = todo impostor.
struct Instancia { glm::vec3 lugar; float escala, giro, mistura; };

// Lista de instâncias reenviada a cada quadro.
struct Lista {
    std::vector<Instancia> itens;
    GLuint vbo = 0;

    Lista() { glGenBuffers(1, &vbo); }
    void ligar(GLuint vao) const {
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(Instancia), nullptr);
        glVertexAttribPointer(5, 2, GL_FLOAT, GL_FALSE, sizeof(Instancia), reinterpret_cast<void*>(offsetof(Instancia, giro)));
        for (GLuint a : {4u, 5u}) {
            glEnableVertexAttribArray(a);
            glVertexAttribDivisor(a, 1); // avança 1 por objeto, e não por vértice
        }
    }
    void enviar() const {
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(itens.size() * sizeof(Instancia)), itens.data(), GL_STREAM_DRAW);
    }
    int total() const { return static_cast<int>(itens.size()); }
};

enum class Colisao { NENHUMA, TRONCO, MALHA };

// Como um modelo entra na cena.
struct Receita {
    std::string nome, arquivo;
    OpcoesModelo opcoes;
    bool impostor = true;  // longe vira foto; se não, some aos poucos
    float distancia = 0;   // até onde é 3D, em metros; 0 = pelo tamanho do objeto
    float tamanhos = 3.5f; // nesse caso, quantas vezes o tamanho dele
    Colisao colisao = Colisao::NENHUMA;
    std::vector<Instancia> lugares;
    int grade = 16, foto = 128; // do atlas: ângulos por lado e pixels por foto
    float detalhe = 0;         // até onde usa todos os galhos, em metros
    bool soFoto = false;       // nunca chega perto: nem carrega o 3D
};

// Um modelo carregado, com as suas fotos e todas as cópias dele.
struct Especie {
    std::string nome;
    Modelo modelo;
    std::unique_ptr<Atlas> atlas; // vazio se a espécie some em vez de virar impostor
    std::vector<Instancia> todas;
    Lista perto, meio, longe; // completo, simplificado e foto; na troca, um objeto está em duas
    float detalhe = 0;        // até onde usa a versão completa, em metros; 0 = não há simplificada
    Colisao colisao;
    glm::vec3 centro;     // em relação ao ponto de apoio
    float raio, distancia;
    glm::vec2 caixa{0};   // só com atlas: recorte da foto
    bool soFoto;
    bool pelaEscala;      // objeto maior continua 3D até mais longe
    GLuint vaoImpostor = 0;

    Especie(const Receita& r, ModoAtlas modo) : nome(r.nome), todas(r.lugares), colisao(r.colisao), soFoto(r.soFoto) {
        if (!soFoto) modelo = Modelo(r.arquivo, r.opcoes);
        if (r.impostor) {
            atlas = std::make_unique<Atlas>([&]() -> const Modelo& {
                if (soFoto) modelo = Modelo(r.arquivo, r.opcoes);
                return modelo;
            }, r.arquivo, modo, r.opcoes.natural, r.opcoes.tom, r.grade, r.foto);
            if (soFoto) modelo.liberar();
            centro = atlas->centro;
            raio = atlas->raio;
            caixa = atlas->caixa;
        } else {
            centro = modelo.centro() + modelo.apoio();
            raio = modelo.raio;
        }
        // Com 3,5 vezes o tamanho, cada foto aparece ampliada no máximo umas 1,5 vez.
        pelaEscala = r.distancia <= 0;
        distancia = pelaEscala ? r.tamanhos * 2 * raio : r.distancia;
        for (const Parte& p : modelo.partes) perto.ligar(p.vao);
        for (const Parte& p : modelo.partesSimples) meio.ligar(p.vao);
        if (!modelo.partesSimples.empty()) detalhe = r.detalhe;
        if (atlas) {
            glGenVertexArrays(1, &vaoImpostor);
            longe.ligar(vaoImpostor);
        }
    }

    size_t triangulos() const { return modelo.triangulos * perto.itens.size() + modelo.triangulosSimples * meio.itens.size() + 2 * longe.itens.size(); }
    int chamadas() const { return (perto.total() ? static_cast<int>(modelo.partes.size()) : 0) + (meio.total() ? static_cast<int>(modelo.partesSimples.size()) : 0) + (longe.total() ? 1 : 0); }
};
