#include "graficos/geometria_modelo.hpp"

#include <algorithm>
#include <map>
#include <numeric>
#include <set>
#include <utility>

namespace {

template <class Funcao>
void paraCadaVertice(const std::vector<Grupo>& grupos, Funcao&& funcao) {
    for (const Grupo& g : grupos)
        for (const VerticeModelo& v : g.vertices) funcao(v.posicao, g.material.folha);
}

// Para cada vértice, um número que identifica a peça solta de que ele faz parte.
std::vector<GLuint> identificarPecas(const Grupo& grupo) {
    std::vector<GLuint> pai(grupo.vertices.size());
    std::iota(pai.begin(), pai.end(), 0u);
    const auto raiz = [&](GLuint i) {
        while (pai[i] != i) i = pai[i] = pai[pai[i]];
        return i;
    };
    for (size_t i = 0; i < grupo.indices.size(); i += 3)
        for (size_t k = 1; k < 3; ++k) pai[raiz(grupo.indices[i + k])] = raiz(grupo.indices[i]);
    for (GLuint i = 0; i < pai.size(); ++i) pai[i] = raiz(i);
    return pai;
}

// Mantém só os triângulos das peças aprovadas.
template <class Funcao>
void filtrarPecas(Grupo& grupo, const std::vector<GLuint>& pecas, Funcao&& fica) {
    std::vector<GLuint> indices;
    for (size_t i = 0; i < grupo.indices.size(); i += 3)
        if (fica(pecas[grupo.indices[i]])) indices.insert(indices.end(), {grupo.indices[i], grupo.indices[i + 1], grupo.indices[i + 2]});
    grupo.indices = std::move(indices);
}

// Os maiores galhos que cabem no limite de triângulos.
std::set<GLuint> maioresPecas(const Grupo& grupo, const std::vector<GLuint>& pecas, int maximoTriangulos) {
    struct Galho {
        float area = 0;
        int triangulos = 0;
    };
    std::map<GLuint, Galho> galhos;
    for (size_t i = 0; i < grupo.indices.size(); i += 3) {
        const glm::vec3 a = grupo.vertices[grupo.indices[i]].posicao;
        const glm::vec3 b = grupo.vertices[grupo.indices[i + 1]].posicao;
        const glm::vec3 c = grupo.vertices[grupo.indices[i + 2]].posicao;
        Galho& galho = galhos[pecas[grupo.indices[i]]];
        galho.area += glm::length(glm::cross(b - a, c - a));
        ++galho.triangulos;
    }
    std::vector<std::pair<float, GLuint>> porArea;
    for (const auto& [id, galho] : galhos) porArea.emplace_back(galho.area, id);
    std::sort(porArea.rbegin(), porArea.rend());

    std::set<GLuint> ficam;
    int usados = 0;
    for (const auto& [area, id] : porArea) {
        usados += galhos[id].triangulos;
        if (usados > maximoTriangulos) break;
        ficam.insert(id);
    }
    return ficam;
}

// Usa os vértices da madeira entre 3% e 8% da altura.
void medirTronco(FormaModelo& forma, const std::vector<Grupo>& grupos) {
    const float altura = forma.maximo.y - forma.minimo.y;
    const auto paraCadaPontoDoTronco = [&](auto&& funcao) {
        paraCadaVertice(grupos, [&](glm::vec3 p, bool folha) {
            if (!folha && p.y > forma.minimo.y + 0.03f * altura && p.y < forma.minimo.y + 0.08f * altura) funcao(glm::vec2(p.x, p.z));
        });
    };
    glm::vec2 soma(0);
    float total = 0;
    paraCadaPontoDoTronco([&](glm::vec2 p) {
        soma += p;
        ++total;
    });
    if (total < 3) return;
    forma.eixo = soma / total;
    paraCadaPontoDoTronco([&](glm::vec2 p) { forma.raioTronco += glm::distance(p, forma.eixo) / total; });
}

} // namespace

void recortar(std::vector<Grupo>& grupos, float distancia) {
    glm::vec3 minimo(1e30f), maximo(-1e30f);
    paraCadaVertice(grupos, [&](glm::vec3 p, bool) {
        minimo = glm::min(minimo, p);
        maximo = glm::max(maximo, p);
    });
    const glm::vec3 meio = (minimo + maximo) / 2.0f;
    for (Grupo& g : grupos) {
        const std::vector<GLuint> pecas = identificarPecas(g);
        std::vector<glm::vec3> somas(pecas.size(), glm::vec3(0)); // x, z e quantos vértices
        for (GLuint i = 0; i < pecas.size(); ++i) somas[pecas[i]] += glm::vec3(g.vertices[i].posicao.x, g.vertices[i].posicao.z, 1);
        filtrarPecas(g, pecas, [&](GLuint peca) {
            return glm::distance(glm::vec2(somas[peca]) / somas[peca].z, glm::vec2(meio.x, meio.z)) <= distancia;
        });
    }
}

void limparSobras(std::vector<Grupo>& grupos) {
    constexpr GLuint SEM_USO = ~0u;
    for (Grupo& g : grupos) {
        std::vector<GLuint> novoIndice(g.vertices.size(), SEM_USO);
        std::vector<VerticeModelo> usados;
        for (GLuint& i : g.indices) {
            if (novoIndice[i] == SEM_USO) {
                novoIndice[i] = static_cast<GLuint>(usados.size());
                usados.push_back(g.vertices[i]);
            }
            i = novoIndice[i];
        }
        g.vertices = std::move(usados);
    }
    std::erase_if(grupos, [](const Grupo& g) { return g.indices.empty(); });
}

FormaModelo medirForma(const std::vector<Grupo>& grupos, bool natural) {
    FormaModelo forma;
    paraCadaVertice(grupos, [&](glm::vec3 p, bool) {
        forma.minimo = glm::min(forma.minimo, p);
        forma.maximo = glm::max(forma.maximo, p);
    });
    const glm::vec3 centro = forma.centro();
    paraCadaVertice(grupos, [&](glm::vec3 p, bool) { forma.raio = std::max(forma.raio, glm::length(p - centro)); });
    forma.eixo = {centro.x, centro.z};

    const auto ehFolha = [](const Grupo& g) { return g.material.folha; };
    const bool arvore =
        natural && std::any_of(grupos.begin(), grupos.end(), ehFolha) && !std::all_of(grupos.begin(), grupos.end(), ehFolha);
    if (arvore) medirTronco(forma, grupos);
    return forma;
}

void ajustarNormaisDasFolhas(std::vector<Grupo>& grupos, OpcoesModelo::Folhas direcao) {
    glm::vec3 meio(0);
    float total = 0;
    paraCadaVertice(grupos, [&](glm::vec3 p, bool folha) {
        if (!folha) return;
        meio += p;
        ++total;
    });
    if (total > 0) meio /= total;
    for (Grupo& g : grupos) {
        if (!g.material.folha) continue;
        for (VerticeModelo& v : g.vertices) {
            const glm::vec3 fora =
                direcao == OpcoesModelo::Folhas::CIMA ? glm::vec3(0, 1, 0) : glm::normalize(v.posicao - meio + glm::vec3(0, 1e-3f, 0));
            if (glm::dot(v.normal, fora) < 0) v.normal = -v.normal;
            v.normal = glm::normalize(glm::mix(v.normal, fora, 0.75f));
            v.tangente.w = 0; // sem normal map: a normal já foi trocada
        }
    }
}

Solido extrairSolido(const std::vector<Grupo>& grupos, glm::vec3 apoio) {
    Solido solido;
    for (const Grupo& g : grupos) {
        if (g.material.folha) continue;
        const uint32_t inicio = static_cast<uint32_t>(solido.pontos.size());
        for (const VerticeModelo& v : g.vertices) solido.pontos.push_back(v.posicao + apoio);
        for (const GLuint i : g.indices) solido.indices.push_back(inicio + i);
    }
    return solido;
}

std::vector<Grupo> simplificarGalhos(std::vector<Grupo> grupos, int maximoTriangulos) {
    for (Grupo& g : grupos) {
        if (g.material.folha) continue;
        const std::vector<GLuint> pecas = identificarPecas(g);
        const std::set<GLuint> ficam = maioresPecas(g, pecas, maximoTriangulos);
        filtrarPecas(g, pecas, [&](GLuint peca) { return ficam.contains(peca); });
    }
    std::erase_if(grupos, [](const Grupo& g) { return g.indices.empty(); });
    return grupos;
}
