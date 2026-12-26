#include "app/opcoes.hpp"

#include <algorithm>
#include <bit>
#include <charconv>
#include <cstdio>
#include <functional>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace {

using Valores = std::span<const char* const>;

struct Definicao {
    std::string_view nome, valores, efeito;
    size_t quantos; // valores que vêm depois do nome
    std::function<void(Opcoes&, Valores)> aplicar;
};

template <class Numero>
Numero lerNumero(std::string_view texto) {
    Numero n{};
    const auto [fim, erro] = std::from_chars(texto.data(), texto.data() + texto.size(), n);
    if (erro != std::errc() || fim != texto.data() + texto.size()) throw std::invalid_argument("numero invalido: " + std::string(texto));
    return n;
}
int inteiro(std::string_view texto) {
    return lerNumero<int>(texto);
}
float decimal(std::string_view texto) {
    return lerNumero<float>(texto);
}
int inteiroEntre(std::string_view texto, int minimo, int maximo) {
    return std::clamp(inteiro(texto), minimo, maximo);
}

int potenciaDe2(std::string_view texto, int minimo, int maximo) {
    return static_cast<int>(std::bit_ceil(static_cast<unsigned>(inteiroEntre(texto, minimo, maximo))));
}

template <class Valor>
Valor escolher(std::string_view texto, std::initializer_list<std::pair<std::string_view, Valor>> validos) {
    for (const auto& [nome, valor] : validos)
        if (nome == texto) return valor;
    throw std::invalid_argument("valor invalido: " + std::string(texto));
}

void lerCamera(Opcoes& o, Valores v) {
    o.olhar = Olhar::LIVRE;
    o.camera.posicao = {decimal(v[0]), decimal(v[1]), decimal(v[2])};
    o.camera.yaw = decimal(v[3]);
    o.camera.pitch = decimal(v[4]);
}

const std::vector<Definicao>& definicoes() {
    using O = Opcoes;
    using V = Valores;
    static const std::vector<Definicao> lista{
        {"--cena", "floresta|cadeiras|vitrine", "cenário", 1,
         [](O& o, V v) {
             o.cenario =
                 escolher<Cenario>(v[0], {{"floresta", Cenario::FLORESTA}, {"cadeiras", Cenario::CADEIRAS}, {"vitrine", Cenario::VITRINE}});
         }},
        {"--quantidade", "n", "objetos na cena", 1, [](O& o, V v) { o.quantidade = std::max(inteiro(v[0]), 1); }},
        {"--plano", "", "chão liso, sem relevo", 0, [](O& o, V) { o.plano = true; }},
        {"--modo", "auto|3d|impostor", "técnica usada", 1,
         [](O& o, V v) {
             o.ajustes.modo = escolher<Modo>(v[0], {{"auto", Modo::AUTOMATICO}, {"3d", Modo::TRES_D}, {"impostor", Modo::IMPOSTOR}});
         }},
        {"--distancia", "metros", "até onde a cadeira é 3D", 1,
         [](O& o, V v) { o.ajustes.alcance = std::clamp(decimal(v[0]) / ALCANCE_CADEIRA, 0.2f, 5.0f); }},
        {"--alcance", "x", "multiplica a distância do 3D de todos os modelos", 1,
         [](O& o, V v) { o.ajustes.alcance = std::clamp(decimal(v[0]), 0.2f, 4.0f); }},
        {"--msaa", "0|2|4", "suavização por amostras", 1,
         [](O& o, V v) { o.ajustes.msaa = escolher<int>(v[0], {{"0", 0}, {"2", 2}, {"4", 4}}); }},
        {"--fxaa", "", "suavização na imagem pronta", 0, [](O& o, V) { o.ajustes.fxaa = true; }},
        {"--realce", "", "pinta os impostores de azul", 0, [](O& o, V) { o.ajustes.realce = true; }},
        {"--resolucao", "50..100", "resolução fixa, em %", 1,
         [](O& o, V v) {
             o.ajustes.resolucao = inteiroEntre(v[0], RESOLUCAO_MINIMA, RESOLUCAO_MAXIMA);
             o.ajustes.resolucaoAuto = false;
         }},
        {"--camera", "x y z yaw pitch", "começa na câmera livre, nessa posição", 5, lerCamera},
        {"--visao", "3|1", "começa em 3ª ou 1ª pessoa", 1,
         [](O& o, V v) { o.olhar = escolher<Olhar>(v[0], {{"3", Olhar::TERCEIRA}, {"1", Olhar::PRIMEIRA}}); }},
        {"--inicio", "x z", "onde o personagem aparece", 2, [](O& o, V v) { o.inicio = {decimal(v[0]), decimal(v[1])}; }},
        {"--atlas", "0..3", "abre o atlas em cor, normal, profundidade ou rugosidade/metal", 1,
         [](O& o, V v) { o.canalAtlas = inteiroEntre(v[0], 0, 3); }},
        {"--refazer-atlas", "", "tira as fotos de novo e salva por cima", 0, [](O& o, V) { o.modoAtlas = ModoAtlas::REFAZER; }},
        {"--atlas-bruto", "", "usa o atlas sem compressão, para comparar", 0, [](O& o, V) { o.modoAtlas = ModoAtlas::BRUTO; }},
        {"--fotos", "n px", "testa outro atlas nas árvores: n x n ângulos, com px pixels cada", 2,
         [](O& o, V v) { o.atlasArvores = MedidasAtlas{.grade = potenciaDe2(v[0], 4, 16), .foto = potenciaDe2(v[1], 64, 1024)}; }},
        {"--foto", "saida.ppm", "salva uma imagem sem abrir janela", 1, [](O& o, V v) { o.foto = v[0]; }},
        {"--medir", "", "compara os modos e mostra as tabelas", 0,
         [](O& o, V) {
             if (o.medir == O::Medir::NADA) o.medir = O::Medir::QUADROS;
         }},
        {"--etapas", "", "mostra quanto cada parte do quadro custa na GPU", 0, [](O& o, V) { o.medir = O::Medir::ETAPAS; }},
        {"--tamanho", "l a", "da imagem em --foto, --medir e --etapas, em pixels", 2,
         [](O& o, V v) { o.tamanho = {inteiroEntre(v[0], 64, 7680), inteiroEntre(v[1], 64, 4320)}; }},
        {"--ajuda", "", "mostra esta lista", 0, [](O& o, V) { o.ajuda = true; }},
    };
    return lista;
}

} // namespace

Opcoes lerOpcoes(std::span<const char* const> argumentos) {
    Opcoes opcoes;
    opcoes.modelo = MODELO_PADRAO;
    while (!argumentos.empty()) {
        const std::string_view nome = argumentos.front();
        argumentos = argumentos.subspan(1);
        if (!nome.starts_with("--")) { // o caminho de um modelo
            opcoes.modelo = nome;
            opcoes.cenario = Cenario::CADEIRAS;
            continue;
        }
        const auto achada = std::ranges::find(definicoes(), nome, &Definicao::nome);
        if (achada == definicoes().end()) throw std::invalid_argument("opcao desconhecida: " + std::string(nome));
        if (argumentos.size() < achada->quantos) throw std::invalid_argument("faltam valores para " + std::string(nome));
        achada->aplicar(opcoes, argumentos.first(achada->quantos));
        argumentos = argumentos.subspan(achada->quantos);
    }
    return opcoes;
}

void mostrarAjuda() {
    std::printf("Uso: impostor_demo [modelo.glb] [opcoes]\n\n");
    for (const Definicao& d : definicoes()) {
        const std::string uso = std::string(d.nome) + " " + std::string(d.valores);
        std::printf("  %-34s %s\n", uso.c_str(), std::string(d.efeito).c_str());
    }
}
