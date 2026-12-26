#include "graficos/suavizacao.hpp"

#include <algorithm>

#include "graficos/alvo_fora_da_tela.hpp"

Suavizacao::Suavizacao() {
    glBindTexture(GL_TEXTURE_2D, imagem.id());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGetIntegerv(GL_MAX_SAMPLES, &maximoAmostras);
}

glm::ivec2 Suavizacao::comecar(glm::ivec2 tamanhoFinal, int msaa, bool fxaa, int resolucao) {
    tamanhoDestino = tamanhoFinal;
    const glm::ivec2 tamanho = glm::max(tamanhoFinal * resolucao / 100, 1);
    msaa = std::min(msaa, maximoAmostras);
    ativa = msaa > 0 || fxaa || resolucao < 100;
    if (!ativa) return tamanho; // desenha direto no destino, sem custo extra
    usarFxaa = fxaa;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &destino);
    preparar(tamanho, msaa);
    glBindFramebuffer(GL_FRAMEBUFFER, msaa ? fboMulti.id() : fboSimples.id());
    return tamanho;
}

void Suavizacao::preparar(glm::ivec2 tamanho, int novasAmostras) {
    if (tamanho == interno && novasAmostras == amostras) return;
    interno = tamanho;
    amostras = novasAmostras;
    glBindTexture(GL_TEXTURE_2D, imagem.id());
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, interno.x, interno.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glBindFramebuffer(GL_FRAMEBUFFER, fboSimples.id());
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, imagem.id(), 0);
    // Sem MSAA, a profundidade fica na própria imagem simples.
    glBindRenderbuffer(GL_RENDERBUFFER, profundidade.id());
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, amostras, GL_DEPTH_COMPONENT24, interno.x, interno.y);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, amostras ? 0 : profundidade.id());
    conferirFramebuffer("suavizacao");
    if (!amostras) return;
    glBindRenderbuffer(GL_RENDERBUFFER, corMulti.id());
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, amostras, GL_RGBA8, interno.x, interno.y);
    glBindFramebuffer(GL_FRAMEBUFFER, fboMulti.id());
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, corMulti.id());
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, profundidade.id());
    conferirFramebuffer("suavizacao com MSAA");
}

void Suavizacao::terminar() {
    if (!ativa) return;
    if (amostras) { // a média dos pontos de cada pixel
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fboMulti.id());
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fboSimples.id());
        glBlitFramebuffer(0, 0, interno.x, interno.y, 0, 0, interno.x, interno.y, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    }
    if (usarFxaa) aplicarFxaa();
    else copiarParaDestino();
    glViewport(0, 0, tamanhoDestino.x, tamanhoDestino.y);
}

void Suavizacao::aplicarFxaa() const {
    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(destino));
    glViewport(0, 0, tamanhoDestino.x, tamanhoDestino.y);
    glDisable(GL_DEPTH_TEST);
    programaFxaa.usar();
    programaFxaa.enviarTextura("uImagem", 0, imagem.id());
    glBindVertexArray(vao.id());
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

// Estica até o tamanho final, se for preciso.
void Suavizacao::copiarParaDestino() const {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fboSimples.id());
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(destino));
    glBlitFramebuffer(0, 0, interno.x, interno.y, 0, 0, tamanhoDestino.x, tamanhoDestino.y, GL_COLOR_BUFFER_BIT, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(destino));
}
