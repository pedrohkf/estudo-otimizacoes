#include "impostor/fotografo.hpp"

#include <glm/gtc/matrix_transform.hpp>

#include "graficos/alvo_fora_da_tela.hpp"
#include "graficos/programa.hpp"

namespace {

constexpr const char* SHADER_VERTICES = "modelo.vert";
constexpr const char* SHADER_PIXELS = "atlas_gravar.frag";

// Guarda o destino do desenho e devolve ao sair de escopo.
class DestinoAnterior {
public:
    DestinoAnterior() {
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
        glGetIntegerv(GL_VIEWPORT, viewport);
    }
    ~DestinoAnterior() {
        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(fbo));
        glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    }
    DestinoAnterior(const DestinoAnterior&) = delete;
    DestinoAnterior& operator=(const DestinoAnterior&) = delete;

private:
    GLint fbo = 0, viewport[4]{};
};

GLenum anexo(size_t canal) {
    return GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(canal);
}

// Uma textura vazia por canal, ligada ao framebuffer.
TexturasAtlas criarAlvos(const Framebuffer& fbo, int lado, int niveis) {
    TexturasAtlas texturas;
    glBindFramebuffer(GL_FRAMEBUFFER, fbo.id());
    for (size_t k = 0; k < TOTAL_CANAIS; ++k) {
        texturas[k] = Textura::criar();
        glBindTexture(GL_TEXTURE_2D, texturas[k].id());
        glTexImage2D(GL_TEXTURE_2D, 0, FORMATOS_ATLAS[k].interno, lado, lado, 0, FORMATOS_ATLAS[k].formato, GL_UNSIGNED_BYTE, nullptr);
        configurarFiltroAtlas(GL_LINEAR, niveis);
        glFramebufferTexture2D(GL_FRAMEBUFFER, anexo(k), GL_TEXTURE_2D, texturas[k].id(), 0);
    }
    return texturas;
}

// Câmera sem perspectiva, olhando para o centro a partir da direção pedida.
glm::mat4 cameraDaFoto(const Enquadramento& e, glm::vec3 direcao) {
    const glm::vec3 cima = direcao.y > 0.999f ? glm::vec3(0, 0, -1) : glm::vec3(0, 1, 0);
    return glm::ortho(-e.raio, e.raio, -e.raio, e.raio, 0.0f, 2 * e.raio) * glm::lookAt(e.centro + direcao * e.raio, e.centro, cima);
}

// Reduz o rascunho para o lugar da foto (i, j) no atlas, um canal por vez.
void copiarFoto(const Framebuffer& atlas, int ladoRascunho, int foto, int i, int j) {
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, atlas.id());
    for (size_t k = 0; k < TOTAL_CANAIS; ++k) {
        std::array<GLenum, TOTAL_CANAIS> soEste{GL_NONE, GL_NONE, GL_NONE};
        soEste[k] = anexo(k);
        glReadBuffer(anexo(k));
        glDrawBuffers(static_cast<GLsizei>(k) + 1, soEste.data());
        glBlitFramebuffer(0, 0, ladoRascunho, ladoRascunho, i * foto, j * foto, (i + 1) * foto, (j + 1) * foto, GL_COLOR_BUFFER_BIT,
                          GL_LINEAR);
    }
}

} // namespace

TexturasAtlas fotografar(const Modelo& modelo, const MedidasAtlas& medidas, const Enquadramento& enquadramento, bool natural) {
    const DestinoAnterior destinoAnterior;

    // Cada foto é tirada com o dobro do tamanho e reduzida: isso suaviza as bordas.
    const int ladoRascunho = medidas.foto * 2;
    const Renderbuffer profundidade = Renderbuffer::criar();
    glBindRenderbuffer(GL_RENDERBUFFER, profundidade.id());
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, ladoRascunho, ladoRascunho);
    const Framebuffer fboRascunho = Framebuffer::criar(), fboAtlas = Framebuffer::criar();
    const TexturasAtlas rascunho = criarAlvos(fboRascunho, ladoRascunho, medidas.niveis());
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, profundidade.id());
    conferirFramebuffer("rascunho do atlas");
    TexturasAtlas atlas = criarAlvos(fboAtlas, medidas.lado(), medidas.niveis());
    conferirFramebuffer("atlas");

    const Programa programa(SHADER_VERTICES, SHADER_PIXELS);
    programa.usar();
    programa.enviar("uNatural", natural ? 1 : 0);
    programa.enviar("uModelo", glm::translate(glm::mat4(1.0f), modelo.forma.apoio()));
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_FRAMEBUFFER_SRGB); // grava a cor em sRGB e reduz em luz linear
    glClearColor(0, 0, 0, 0);
    constexpr std::array<GLenum, TOTAL_CANAIS> TODOS{GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
    for (int j = 0; j < medidas.grade; ++j)
        for (int i = 0; i < medidas.grade; ++i) {
            glBindFramebuffer(GL_FRAMEBUFFER, fboRascunho.id());
            glDrawBuffers(TOTAL_CANAIS, TODOS.data());
            glViewport(0, 0, ladoRascunho, ladoRascunho);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            programa.enviar("uViewProj", cameraDaFoto(enquadramento, medidas.direcao(i, j)));
            modelo.completa.desenhar(programa, 1, false);
            copiarFoto(fboAtlas, ladoRascunho, medidas.foto, i, j);
        }
    glDisable(GL_FRAMEBUFFER_SRGB);

    for (const Textura& t : atlas) {
        glBindTexture(GL_TEXTURE_2D, t.id());
        configurarFiltroAtlas(GL_LINEAR_MIPMAP_LINEAR, medidas.niveis());
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    return atlas;
}

std::string codigoDasFotos() {
    return lerShader(SHADER_VERTICES) + lerShader(SHADER_PIXELS);
}
