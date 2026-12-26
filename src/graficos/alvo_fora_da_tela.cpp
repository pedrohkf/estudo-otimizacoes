#include "graficos/alvo_fora_da_tela.hpp"

#include <fstream>
#include <stdexcept>
#include <vector>

void conferirFramebuffer(const char* dono) {
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error(std::string("framebuffer incompleto: ") + dono);
}

AlvoForaDaTela::AlvoForaDaTela(glm::ivec2 tamanhoEmPixels) : tamanho(tamanhoEmPixels) {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo.id());
    glBindRenderbuffer(GL_RENDERBUFFER, cor.id());
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, tamanho.x, tamanho.y);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, cor.id());
    glBindRenderbuffer(GL_RENDERBUFFER, profundidade.id());
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, tamanho.x, tamanho.y);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, profundidade.id());
    conferirFramebuffer("alvo fora da tela");
}

void AlvoForaDaTela::salvarPpm(const std::string& caminho) const {
    const size_t bytesPorLinha = static_cast<size_t>(tamanho.x) * 3;
    std::vector<char> pixels(bytesPorLinha * static_cast<size_t>(tamanho.y));
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, tamanho.x, tamanho.y, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    if (const GLenum erro = glGetError()) throw std::runtime_error("erro do OpenGL: " + std::to_string(erro));
    std::ofstream arquivo(caminho, std::ios::binary);
    arquivo << "P6\n" << tamanho.x << ' ' << tamanho.y << "\n255\n";
    for (int y = tamanho.y - 1; y >= 0; --y) // o OpenGL começa por baixo
        arquivo.write(&pixels[static_cast<size_t>(y) * bytesPorLinha], static_cast<std::streamsize>(bytesPorLinha));
    if (!arquivo) throw std::runtime_error("nao consegui salvar a foto");
}
