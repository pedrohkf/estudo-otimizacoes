# Impostor demo

Estudo de otimização de jogos em C++ e OpenGL 3.3, com foco em PC fraco.

**A ideia:** trocar objetos 3D distantes por fotos deles, tiradas de vários ângulos.
De perto, o objeto é 3D de verdade. De longe, é uma foto que ainda reage à luz.

**O resultado:** 10.000 cadeiras passaram de 266 ms para 4,3 ms por quadro em uma Intel UHD integrada
([medições](docs/03-medicoes.md)).

## Documentos

| Documento | O que tem |
|---|---|
| [1. A ideia e os conceitos](docs/01-ideia-e-conceitos.md) | a ideia original, os nomes técnicos e onde ela funciona ou quebra |
| [2. Como o demo funciona](docs/02-como-o-demo-funciona.md) | o caminho de um quadro, os arquivos e as decisões tomadas |
| [3. Medições](docs/03-medicoes.md) | todos os números medidos e como repetir |
| [4. Ideias futuras](docs/04-ideias-futuras.md) | atlas sem abrir o 3D, geração por área, streaming, cidade e NPCs |
| [5. Roteiro](docs/05-roteiro.md) | o que está feito, o que falta e o que estudar |

## Compilar e rodar

```sh
cmake -S . -B build -G Ninja   # só na primeira vez; baixa GLFW, GLM, Dear ImGui e Jolt
cmake --build build            # a primeira leva alguns minutos, por causa da Jolt
./build/impostor_demo                 # a floresta
./build/impostor_demo --cena cadeiras  # o teste original
```

Testes, sem abrir janela:

```sh
ctest --test-dir build --output-on-failure
```

Para ver outro modelo no teste das cadeiras, passe o caminho de um `.glb`. Os autores dos modelos estão em
[modelos/CREDITOS.md](modelos/CREDITOS.md).

## Controles

| Controle | Ação |
|---|---|
| Clique na cena | captura o mouse para olhar em volta |
| W A S D | anda |
| Shift | corre |
| Espaço | pula |
| C | alterna a câmera: 3ª pessoa, 1ª pessoa e livre |
| E / Q | sobe / desce, só na câmera livre |
| Setas ↑ ↓ | mais ou menos 100 objetos |
| I | alterna entre automático, 3D e impostor |
| T | mostra ou esconde o atlas |
| V | liga ou desliga o vsync (desligue para ver o FPS real) |
| Esc | solta o mouse; de novo, fecha |

## Opções de linha de comando

| Opção | Efeito |
|---|---|
| `--cena floresta\|cadeiras\|vitrine` | cenário; a vitrine mostra um exemplar de cada modelo |
| `--quantidade n` | objetos na cena |
| `--modo auto\|3d\|impostor` | técnica usada |
| `--distancia metros` | até onde a cadeira é 3D completa |
| `--resolucao 50..100` | resolução fixa, em %; sem isso, ela se ajusta sozinha para manter 60 FPS |
| `--tamanho l a` | tamanho da imagem em `--foto` e `--medir`, em pixels |
| `--etapas` | mostra quanto cada parte do quadro custa na GPU |
| `--fotos n px` | testa outro atlas nas árvores: n x n ângulos, com px pixels cada |
| `--alcance x` | multiplica a distância do 3D de todos os modelos |
| `--msaa 0\|2\|4`, `--fxaa` | suavização de bordas |
| `--realce` | pinta os impostores de azul |
| `--atlas 0..3` | abre o atlas em cor, normal, profundidade ou rugosidade/metal |
| `--camera x y z yaw pitch` | começa na câmera livre, nessa posição |
| `--visao 3\|1` | começa em 3ª ou 1ª pessoa |
| `--inicio x z` | onde o personagem aparece |
| `--plano` | chão liso, sem relevo |
| `--foto saida.ppm` | salva uma imagem sem abrir janela |
| `--refazer-atlas` | tira as fotos de novo e salva por cima |
| `--atlas-bruto` | usa o atlas sem compressão, para comparar |
| `--medir` | compara os modos e mostra as tabelas (com `--cena cadeiras` ou `floresta`) |
| `--ajuda` | lista todas as opções |
