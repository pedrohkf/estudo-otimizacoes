#include <cstdio>
#include <exception>
#include <span>
#include <stdexcept>

#include "app/aplicacao.hpp"
#include "app/opcoes.hpp"

int main(int argc, char** argv) {
    try {
        const Opcoes opcoes = lerOpcoes(std::span<const char* const>(argv, static_cast<size_t>(argc)).subspan(1));
        if (opcoes.ajuda) mostrarAjuda();
        else executar(opcoes);
        return 0;
    } catch (const std::invalid_argument& erro) {
        std::fprintf(stderr, "%s\nuse --ajuda para ver as opcoes\n", erro.what());
    } catch (const std::exception& erro) {
        std::fprintf(stderr, "%s\n", erro.what());
    }
    return 1;
}
