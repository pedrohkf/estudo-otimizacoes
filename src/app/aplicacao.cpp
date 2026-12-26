#include "app/aplicacao.hpp"

#include <cstdio>
#include <filesystem>
#include <stdexcept>

#include "app/janela.hpp"
#include "app/sessao.hpp"
#include "graficos/alvo_fora_da_tela.hpp"
#include "medicao/benchmarks.hpp"

namespace {

// As medições das cadeiras são no chão liso, para continuarem comparáveis.
bool usaChaoLiso(const Opcoes& o) {
    const bool medindoCadeiras = o.medir != Opcoes::Medir::NADA && o.cenario == Cenario::CADEIRAS;
    return o.plano || o.cenario == Cenario::VITRINE || medindoCadeiras;
}

std::vector<Receita> criarReceitas(const Opcoes& o, const Terreno& terreno) {
    switch (o.cenario) {
        case Cenario::FLORESTA: return criarFloresta(terreno);
        case Cenario::CADEIRAS: return criarCadeiras(terreno, o.modelo);
        case Cenario::VITRINE: return criarVitrine(terreno);
    }
    return {};
}

std::vector<Receita> prepararReceitas(const Opcoes& o, const Terreno& terreno) {
    std::vector<Receita> receitas = criarReceitas(o, terreno);
    if (o.atlasArvores)
        for (Receita& r : receitas)
            if (r.colisao == Colisao::TRONCO) r.atlas = *o.atlasArvores;
    // Alguns modelos não vão no repositório, por causa da licença: segue sem eles.
    std::erase_if(receitas, [](const Receita& r) {
        const bool falta = !std::filesystem::exists(r.arquivo);
        if (falta) std::fprintf(stderr, "aviso: falta %s (veja modelos/CREDITOS.md)\n", r.arquivo.c_str());
        return falta;
    });
    if (receitas.empty()) throw std::runtime_error("nenhum modelo encontrado; veja modelos/CREDITOS.md");
    return receitas;
}

void medir(const Opcoes& o, Cena& cena, Renderizador& renderizador) {
    const AlvoForaDaTela alvo(o.tamanho);
    const Bancada bancada{renderizador, cena, o.tamanho};
    if (o.cenario == Cenario::CADEIRAS) medirCadeiras(bancada, o.camera, o.ajustes.alcance);
    else if (o.medir == Opcoes::Medir::ETAPAS) medirEtapas(bancada);
    else medirVistas(bancada);
}

void tirarFoto(const Opcoes& o, Sessao& sessao) {
    constexpr int QUADROS = 30; // dá tempo de o personagem cair e parar no chão
    const AlvoForaDaTela alvo(o.tamanho);
    for (int i = 0; i < QUADROS; ++i) {
        sessao.avancar(o.tamanho);
        glFinish();
    }
    alvo.salvarPpm(o.foto);
}

} // namespace

void executar(const Opcoes& opcoes) {
    const Janela janela(!opcoes.foraDaTela());
    const Terreno terreno(usaChaoLiso(opcoes));
    Cena cena(prepararReceitas(opcoes, terreno), opcoes.modoAtlas, terreno, opcoes.cenario == Cenario::FLORESTA);
    Renderizador renderizador(terreno);
    if (opcoes.medir != Opcoes::Medir::NADA) return medir(opcoes, cena, renderizador);

    Sessao sessao(janela.glfw(), opcoes, cena, renderizador);
    if (!opcoes.foto.empty()) tirarFoto(opcoes, sessao);
    else sessao.jogar();
}
