// Confere o que é desenhado e com que detalhe. São só contas: não precisa de GPU.
#include <array>
#include <cmath>

#include "conferir.hpp"
#include "graficos/camera.hpp"
#include "renderizacao/ajustes.hpp"
#include "visibilidade/selecao.hpp"

namespace {

constexpr float AUSENTE = NivelDetalhe::AUSENTE;

// Na origem, olhando para -Z.
Observador observador() {
    Camera camera;
    camera.posicao = {0, 0, 0};
    camera.pitch = 0;
    return {.frustum = Frustum(camera.projecao(16.0f / 9.0f) * camera.view()), .posicao = camera.posicao};
}

// 3D até 20 m, com todos os triângulos só até 10 m.
RegraDetalhe arvore() {
    return {.raio = 1, .distancia3d = 20, .distanciaCompleta = 10, .temImpostor = true};
}

bool quase(float a, float b) {
    return std::abs(a - b) < 1e-4f;
}

void frustum(Relatorio& r) {
    const Frustum f = observador().frustum;
    r.conferir(f.toca({0, 0, -10}, 1), "na frente aparece");
    r.conferir(!f.toca({0, 0, 10}, 1), "atras nao aparece");
    r.conferir(!f.toca({100, 0, -10}, 1), "muito ao lado nao aparece");
    r.conferir(f.toca({100, 0, -10}, 95), "grande o bastante para entrar na tela aparece");
}

void niveis(Relatorio& r) {
    const Observador o = observador();
    const NivelDetalhe perto = escolherNivel(arvore(), o, 5, 1);
    r.conferir(perto.completo == 1 && perto.simplificado == AUSENTE && perto.impostor == AUSENTE, "perto: so o completo");
    const NivelDetalhe medio = escolherNivel(arvore(), o, 15, 1);
    r.conferir(medio.completo == AUSENTE && medio.simplificado == 1 && medio.impostor == AUSENTE, "medio: so o simplificado");
    const NivelDetalhe longe = escolherNivel(arvore(), o, 50, 1);
    r.conferir(longe.completo == AUSENTE && longe.simplificado == AUSENTE && longe.impostor == 0, "longe: so a foto");
}

// Na troca, o que uma versão deixa a outra ocupa: não pode sobrar buraco.
void trocas(Relatorio& r) {
    const NivelDetalhe primeira = escolherNivel(arvore(), observador(), 11, 1);
    r.conferir(quase(primeira.completo, 0.5f) && quase(primeira.simplificado, -0.5f), "completo e simplificado se completam");
    const NivelDetalhe segunda = escolherNivel(arvore(), observador(), 22, 1);
    r.conferir(quase(segunda.simplificado, 0.5f) && quase(segunda.impostor, 0.5f), "simplificado e foto se completam");
}

void modosEEspecies(Relatorio& r) {
    Observador o = observador();
    r.conferir(escolherNivel(arvore(), o, 30, 2).impostor == AUSENTE, "o dobro do tamanho fica 3D ate o dobro da distancia");
    RegraDetalhe capim = arvore();
    capim.temImpostor = false;
    r.conferir(!escolherNivel(capim, o, 50, 1).visivel(), "sem foto, some ao longe");
    RegraDetalhe montanha = arvore();
    montanha.soImpostor = true;
    r.conferir(escolherNivel(montanha, o, 1, 1).impostor == 0, "so foto: nunca vira 3D");
    o.modo = Modo::TRES_D;
    r.conferir(escolherNivel(arvore(), o, 500, 1).completo == 1, "modo 3D: completo a qualquer distancia");
    o.modo = Modo::IMPOSTOR;
    r.conferir(escolherNivel(arvore(), o, 1, 1).impostor == 0, "modo impostor: foto mesmo de perto");
}

void selecao(Relatorio& r) {
    const auto em = [](float x, float z) { return Instancia{{x, 0, z}, 1, 0, 1}; };
    const std::array instancias{em(0, -8), em(0, 30), em(0, -3), em(0, -60), em(0, -200)};
    Observador o = observador();
    o.distanciaMaxima = 110;
    Selecao s;
    selecionar(instancias, arvore(), o, s);
    r.conferir(s.visiveis == 3, "descarta o que esta atras e o que a nevoa esconde");
    r.conferir(s.completos.size() == 2 && s.completos[0].lugar.z == -3, "desenha do mais perto para o mais longe");
    r.conferir(s.impostores.size() == 1, "o distante vira foto");
    o.descartarForaDaTela = false;
    selecionar(instancias, arvore(), o, s);
    r.conferir(s.visiveis == 4, "sem descarte, o de tras tambem entra");
}

void resolucaoAutomatica(Relatorio& r) {
    r.conferir(resolucaoPara60Fps(100, 40, 27) == 70, "GPU lenta: baixa a resolucao");
    r.conferir(resolucaoPara60Fps(70, 60, 8) == 75, "GPU folgada: sobe um degrau");
    r.conferir(resolucaoPara60Fps(80, 60, 13) == 80, "no meio termo: nao mexe");
    r.conferir(resolucaoPara60Fps(55, 10, 200) == 50, "nunca passa do minimo");
    r.conferir(resolucaoPara60Fps(80, 60, 0) == 80, "sem medida: nao mexe");
}

} // namespace

int main() {
    Relatorio relatorio;
    frustum(relatorio);
    niveis(relatorio);
    trocas(relatorio);
    modosEEspecies(relatorio);
    selecao(relatorio);
    resolucaoAutomatica(relatorio);
    return relatorio.terminar();
}
