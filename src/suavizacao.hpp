#pragma once
#include <algorithm>
#include <stdexcept>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include "shader.hpp"

// Antialiasing. A cena é desenhada em uma imagem à parte e depois vai para o
// destino. MSAA: vários testes de cobertura por pixel, e a média no final.
// FXAA: procura bordas na imagem pronta e as mistura.
class Suavizacao {
    GLuint fboMulti = 0, fboSimples = 0, corMulti = 0, profundidade = 0, imagem = 0, vao = 0;
    GLuint programa = criarPrograma("tela.vert", "fxaa.frag");
    int largura = 0, altura = 0, amostras = -1, maximo = 0;
    GLint destino = 0;
    int larguraFinal = 0, alturaFinal = 0;
    bool ativa = false, usarFxaa = false;

    static void conferir() {
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) throw std::runtime_error("framebuffer da suavizacao incompleto");
    }

    void preparar(int l, int a, int n) {
        if (l == largura && a == altura && n == amostras) return;
        largura = l;
        altura = a;
        amostras = n;
        glBindTexture(GL_TEXTURE_2D, imagem);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, l, a, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glBindFramebuffer(GL_FRAMEBUFFER, fboSimples);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, imagem, 0);
        // Sem MSAA, a profundidade fica na própria imagem simples.
        glBindRenderbuffer(GL_RENDERBUFFER, profundidade);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, n, GL_DEPTH_COMPONENT24, l, a);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, n ? 0 : profundidade);
        conferir();
        if (!n) return;
        glBindRenderbuffer(GL_RENDERBUFFER, corMulti);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, n, GL_RGBA8, l, a);
        glBindFramebuffer(GL_FRAMEBUFFER, fboMulti);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, corMulti);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, profundidade);
        conferir();
    }

public:
    Suavizacao() {
        glGenFramebuffers(1, &fboMulti);
        glGenFramebuffers(1, &fboSimples);
        glGenRenderbuffers(1, &corMulti);
        glGenRenderbuffers(1, &profundidade);
        glGenVertexArrays(1, &vao);
        glGenTextures(1, &imagem);
        glBindTexture(GL_TEXTURE_2D, imagem);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGetIntegerv(GL_MAX_SAMPLES, &maximo);
    }

    // resolucao: % do tamanho final em que a cena é desenhada. Devolve esse tamanho.
    glm::ivec2 comecar(int l, int a, int msaa, bool fxaa, int resolucao) {
        larguraFinal = l;
        alturaFinal = a;
        l = std::max(l * resolucao / 100, 1);
        a = std::max(a * resolucao / 100, 1);
        msaa = std::min(msaa, maximo);
        ativa = msaa > 0 || fxaa || resolucao < 100;
        if (!ativa) return {l, a}; // desenha direto no destino, sem custo extra
        usarFxaa = fxaa;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &destino);
        preparar(l, a, msaa);
        glBindFramebuffer(GL_FRAMEBUFFER, msaa ? fboMulti : fboSimples);
        return {l, a};
    }

    void terminar() {
        if (!ativa) return;
        if (amostras) { // a média dos pontos de cada pixel
            glBindFramebuffer(GL_READ_FRAMEBUFFER, fboMulti);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fboSimples);
            glBlitFramebuffer(0, 0, largura, altura, 0, 0, largura, altura, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        }
        if (usarFxaa) {
            glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(destino));
            glViewport(0, 0, larguraFinal, alturaFinal);
            glDisable(GL_DEPTH_TEST);
            glUseProgram(programa);
            usarTextura(programa, "uImagem", 0, imagem);
            glBindVertexArray(vao);
            glDrawArrays(GL_TRIANGLES, 0, 3);
        } else { // estica até o tamanho final, se for preciso
            glBindFramebuffer(GL_READ_FRAMEBUFFER, fboSimples);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(destino));
            glBlitFramebuffer(0, 0, largura, altura, 0, 0, larguraFinal, alturaFinal, GL_COLOR_BUFFER_BIT, GL_LINEAR);
            glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(destino));
        }
        glViewport(0, 0, larguraFinal, alturaFinal);
    }
};
