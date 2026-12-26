#include "graficos/modelo.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <stdexcept>

#include "graficos/leitor_glb.hpp"

namespace {

Parte enviarGrupo(const Grupo& grupo) {
    Parte parte;
    parte.totalIndices = static_cast<GLsizei>(grupo.indices.size());
    parte.material = grupo.material;
    glBindVertexArray(parte.vao.id());
    glBindBuffer(GL_ARRAY_BUFFER, parte.vertices.id());
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(grupo.vertices.size() * sizeof(VerticeModelo)), grupo.vertices.data(),
                 GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, parte.indices.id());
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(grupo.indices.size() * sizeof(GLuint)), grupo.indices.data(),
                 GL_STATIC_DRAW);
    const auto atributo = [](GLuint numero, GLint componentes, size_t inicio) {
        glVertexAttribPointer(numero, componentes, GL_FLOAT, GL_FALSE, sizeof(VerticeModelo), reinterpret_cast<void*>(inicio));
        glEnableVertexAttribArray(numero);
    };
    atributo(0, 3, offsetof(VerticeModelo, posicao));
    atributo(1, 3, offsetof(VerticeModelo, normal));
    atributo(2, 4, offsetof(VerticeModelo, tangente));
    atributo(3, 2, offsetof(VerticeModelo, uv));
    glBindVertexArray(0);
    return parte;
}

} // namespace

void Malha::desenhar(const Programa& programa, int quantidade, bool msaa) const {
    for (const Parte& parte : partes) {
        const Material& m = parte.material;
        programa.enviarTextura("uTexCor", 0, m.cor);
        programa.enviarTextura("uTexMetalRug", 1, m.metalRugosidade);
        programa.enviarTextura("uTexNormal", 2, m.normal);
        programa.enviar("uFatorCor", m.fatorCor);
        programa.enviar("uMetal", m.metal);
        programa.enviar("uRugosidade", m.rugosidade);
        programa.enviar("uCorteAlfa", m.corteAlfa);
        programa.enviar("uFolha", m.folha ? 1 : 0);
        programa.enviar("uSuave", msaa ? 1 : 0);
        if (m.doisLados) glDisable(GL_CULL_FACE);
        if (m.folha && msaa) {
            glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
            glEnable(GL_SAMPLE_ALPHA_TO_ONE);
        }
        glBindVertexArray(parte.vao.id());
        glDrawElementsInstanced(GL_TRIANGLES, parte.totalIndices, GL_UNSIGNED_INT, nullptr, quantidade);
        glEnable(GL_CULL_FACE);
        glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        glDisable(GL_SAMPLE_ALPHA_TO_ONE);
    }
}

Modelo::Modelo(const std::string& caminho, const OpcoesModelo& opcoes) {
    std::vector<Grupo> grupos = lerGlb(caminho, opcoes, texturas);
    if (opcoes.recorte > 0) recortar(grupos, opcoes.recorte);
    limparSobras(grupos);
    if (grupos.empty()) throw std::runtime_error("o modelo nao tem triangulos: " + caminho);
    forma = medirForma(grupos, opcoes.natural);
    ajustarNormaisDasFolhas(grupos, opcoes.folhas);

    completa = enviar(grupos);
    if (opcoes.natural) solido = extrairSolido(grupos, forma.apoio());
    if (opcoes.galhosLonge > 0) simplificada = enviar(simplificarGalhos(std::move(grupos), opcoes.galhosLonge));

    const glm::vec3 tamanho = forma.maximo - forma.minimo;
    std::printf("Modelo %s: %zu triangulos em %zu partes | malha %.1f MB | texturas %.1f MB na GPU | %.2f x %.2f x %.2f m\n",
                std::filesystem::path(caminho).filename().c_str(), completa.triangulos, completa.partes.size(),
                static_cast<double>(bytesMalha) / 1e6, static_cast<double>(bytesTexturas()) / 1e6, tamanho.x, tamanho.y, tamanho.z);
}

glm::vec2 Modelo::caixa() const {
    const glm::vec3 meia = (forma.maximo - forma.minimo) / 2.0f;
    return {std::min(glm::length(glm::vec2(meia.x, meia.z)), forma.raio * 1.05f), meia.y};
}

Malha Modelo::enviar(const std::vector<Grupo>& grupos) {
    Malha malha;
    for (const Grupo& g : grupos) {
        malha.triangulos += g.indices.size() / 3;
        malha.partes.push_back(enviarGrupo(g));
        bytesMalha += g.vertices.size() * sizeof(VerticeModelo) + g.indices.size() * sizeof(GLuint);
    }
    return malha;
}
