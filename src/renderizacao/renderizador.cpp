#include "renderizacao/renderizador.hpp"

#include <cstdint>
#include <limits>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>

#include "mundo/personagem.hpp"

namespace {

constexpr int UNIDADE_SOMBRA = 3; // 0 a 2 são as texturas do material

MalhaSimples criarRelevo(const Terreno& t) {
    constexpr int L = Terreno::LADO;
    std::vector<MalhaSimples::Vertice> vertices;
    for (int z = 0; z < L; ++z)
        for (int x = 0; x < L; ++x)
            vertices.push_back(
                {{Terreno::ORIGEM_X + static_cast<float>(x), t.ponto(x, z), Terreno::ORIGEM_Z + static_cast<float>(z)}, t.normal(x, z)});
    const auto indice = [](int x, int z) { return static_cast<GLuint>(Terreno::indice(x, z)); };
    std::vector<GLuint> indices;
    for (int z = 0; z + 1 < L; ++z)
        for (int x = 0; x + 1 < L; ++x) { // corte do canto (0,0) ao (1,1), como em Terreno::altura
            const GLuint inicio = indice(x, z), fim = indice(x + 1, z + 1);
            indices.insert(indices.end(), {inicio, indice(x, z + 1), fim, inicio, fim, indice(x + 1, z)});
        }
    return {vertices, indices};
}

Textura criarRuido() {
    constexpr int LADO = 256;
    std::vector<uint8_t> valores(LADO * LADO);
    uint32_t s = 88172645; // xorshift: sempre o mesmo ruído
    for (uint8_t& v : valores) {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        v = static_cast<uint8_t>(s >> 24);
    }
    Textura textura = Textura::criar();
    glBindTexture(GL_TEXTURE_2D, textura.id());
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, LADO, LADO, 0, GL_RED, GL_UNSIGNED_BYTE, valores.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    return textura;
}

Observador montarObservador(const glm::mat4& viewProj, const Cena& cena, const Camera& camera, const Ajustes& ajustes) {
    return {.frustum = Frustum(viewProj),
            .posicao = camera.posicao,
            .modo = ajustes.modo,
            .alcance = ajustes.alcance,
            .descartarForaDaTela = ajustes.descarte,
            .distanciaMaxima = cena.mata ? Cena::FIM_DA_NEVOA : std::numeric_limits<float>::infinity()};
}

} // namespace

Renderizador::Renderizador(const Terreno& terreno)
    : ruido(criarRuido()),
      relevo(criarRelevo(terreno)),
      corpo(criarCapsula({0, personagem::ALTURA / 2, 0}, glm::vec3(personagem::RAIO), personagem::ALTURA / 2 - personagem::RAIO)),
      viseira(criarCapsula({0, 1.5f, -0.2f}, {0.2f, 0.09f, 0.15f}, 0)) {}

void Renderizador::desenhar(Cena& cena, const Camera& camera, glm::ivec2 tamanho, int quantidade, const Ajustes& ajustes,
                            const Figura& figura, CronometroEtapas* cronometro) {
    const auto marcar = [&](const std::string& etapa) {
        if (cronometro) cronometro->marcar(etapa);
    };
    const Quadro quadro = montarQuadro(cena, camera, tamanho);
    cena.selecionar(quantidade, montarObservador(quadro.viewProj, cena, camera, ajustes));

    if (cronometro) cronometro->comecar();
    const glm::ivec2 interno = suavizacao.comecar(tamanho, ajustes.msaa, ajustes.fxaa, ajustes.resolucao);
    glViewport(0, 0, interno.x, interno.y);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glClearColor(quadro.fundo.r, quadro.fundo.g, quadro.fundo.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Os mais próximos primeiro: eles tampam os de trás e poupam pixels.
    usar(programa3d, quadro);
    programa3d.enviarTextura("uSombra", UNIDADE_SOMBRA, ruido.id());
    for (const auto& e : cena.especies) {
        if (e->em3d() == 0) continue;
        e->desenhar3d(programa3d, ajustes.msaa > 0);
        marcar(e->nome);
    }
    if (figura.visivel) desenharPersonagem(quadro, figura);
    desenharImpostores(quadro, cena, ajustes, Impostores::OBJETOS);
    marcar("impostores");
    desenharChao(quadro, cena.terreno, figura);
    marcar("chao");
    if (cena.mata) {
        desenharCeu(quadro);
        marcar("ceu");
    }
    // As montanhas vêm depois do chão: a parte atrás dos morros nem é calculada.
    Quadro longe = quadro;
    longe.nevoa *= 0.55f; // com a névoa inteira, sumiriam no céu
    desenharImpostores(longe, cena, ajustes, Impostores::PAISAGEM);
    marcar("montanhas");
    suavizacao.terminar();
    marcar("suavizacao");
}

Renderizador::Quadro Renderizador::montarQuadro(const Cena& cena, const Camera& camera, glm::ivec2 tamanho) {
    const float aspecto = static_cast<float>(tamanho.x) / static_cast<float>(tamanho.y);
    return {.viewProj = camera.projecao(aspecto) * camera.view(),
            .camera = camera.posicao,
            .luz = cena.mata ? glm::vec3(0.45f, 0.80f, -0.62f) : glm::vec3(0.5f, 1.0f, 0.7f),
            .fundo = {0.53f, 0.66f, 0.80f},
            .nevoa = cena.terreno.plano ? 0.0f : 0.8f,
            .mata = cena.mata ? 1.0f : 0.0f};
}

void Renderizador::usar(const Programa& programa, const Quadro& quadro) {
    programa.usar();
    programa.enviar("uViewProj", quadro.viewProj);
    programa.enviar("uCamera", quadro.camera);
    programa.enviar("uDirLuz", quadro.luz);
    programa.enviar("uFundo", quadro.fundo);
    programa.enviar("uNevoa", quadro.nevoa);
    programa.enviar("uSol", glm::normalize(quadro.luz));
    programa.enviar("uMata", quadro.mata);
}

void Renderizador::desenharPersonagem(const Quadro& quadro, const Figura& figura) const {
    usar(programaPersonagem, quadro);
    programaPersonagem.enviarTextura("uSombra", UNIDADE_SOMBRA, ruido.id());
    programaPersonagem.enviar("uModelo", glm::rotate(glm::translate(glm::mat4(1.0f), figura.pes), figura.giro, {0, 1, 0}));
    programaPersonagem.enviar("uCor", glm::vec3(0.75f, 0.22f, 0.06f));
    corpo.desenhar();
    programaPersonagem.enviar("uCor", glm::vec3(0.02f, 0.03f, 0.05f));
    viseira.desenhar();
}

void Renderizador::desenharImpostores(const Quadro& quadro, const Cena& cena, const Ajustes& ajustes, Impostores quais) const {
    const bool paisagem = quais == Impostores::PAISAGEM;
    usar(programaImpostor, quadro);
    programaImpostor.enviar("uPaisagem", paisagem ? 1 : 0);
    programaImpostor.enviar("uMsaa", ajustes.msaa > 0 ? 1 : 0);
    programaImpostor.enviar("uRealce", ajustes.realce ? 1.0f : 0.0f);
    if (ajustes.msaa > 0) {
        glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE); // alfa 0.5 liga metade dos pontos
        glEnable(GL_SAMPLE_ALPHA_TO_ONE);      // e a cor é gravada opaca
    }
    for (const auto& e : cena.especies)
        if (e->regra.soImpostor == paisagem) e->desenharImpostores(programaImpostor);
    glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    glDisable(GL_SAMPLE_ALPHA_TO_ONE);
}

void Renderizador::desenharChao(const Quadro& quadro, const Terreno& terreno, const Figura& figura) const {
    if (terreno.plano) { // chão liso das medições
        usar(programaChaoLiso, quadro);
        glBindVertexArray(semVertices.id());
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        return;
    }
    constexpr glm::vec3 LONGE_DE_TUDO(0, -1000, 0); // sem sombra do personagem
    usar(programaTerreno, quadro);
    programaTerreno.enviar("uModelo", glm::mat4(1.0f));
    programaTerreno.enviar("uPes", figura.visivel ? figura.pes : LONGE_DE_TUDO);
    programaTerreno.enviarTextura("uRuido", 0, ruido.id());
    programaTerreno.enviarTextura("uSombra", UNIDADE_SOMBRA, ruido.id());
    relevo.desenhar();
}

// Só onde nada foi desenhado.
void Renderizador::desenharCeu(const Quadro& quadro) const {
    usar(programaCeu, quadro);
    programaCeu.enviar("uTelaParaMundo", glm::inverse(quadro.viewProj));
    glDepthFunc(GL_LEQUAL);
    glBindVertexArray(semVertices.id());
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glDepthFunc(GL_LESS);
}
