# 1. A ideia e os conceitos

## A ideia original

> Pegar um objeto 3D cheio de detalhes, transformar em um "print" de cada ângulo e mostrar na tela
> o print do ângulo que o personagem está olhando. Conforme a distância aumenta, usar imagens com
> menos pixels. Assim, uma cena com muitos itens e iluminação consumiria muito pouco.

Essa técnica existe e se chama **impostor**. A versão usada aqui é a **hemi-octaédrica**.

## O que a ideia economiza

O ganho principal é de **processamento**, não de memória. Uma cadeira tem 19.044 triângulos; o impostor tem 2.

Cópias do mesmo objeto quase não ocupam memória: o modelo fica guardado uma vez e cada cópia é só
uma posição e um giro (16 bytes). O que pesa são as **texturas**: na cadeira, 0,7 MB de malha contra
111,8 MB de texturas.

## Vocabulário

| Termo | O que é |
|---|---|
| **Instancing** | desenhar muitas cópias do mesmo modelo em uma única chamada |
| **LOD** | trocar o modelo por versões mais simples conforme a distância |
| **Mipmap** | versões menores de uma textura, usadas de longe |
| **Atlas** | uma textura grande com todas as fotos |
| **Normal** | para onde cada ponto da superfície aponta; permite calcular a luz |
| **Frustum culling** | não desenhar o que está fora da tela |
| **Baking** | calcular algo antes e guardar pronto |
| **Streaming** | carregar e apagar dados conforme o jogador se move |
| **HLOD** | juntar vários objetos distantes em um só |

## Por que a foto reage à luz

Um print comum viria com a luz "queimada". Cada foto guarda os dados da superfície, sem luz:
cor, normal, profundidade, rugosidade e metal. A luz é calculada na hora, com a mesma fórmula do 3D.

## Onde quebra

- **De perto.** A foto é pequena e fica esticada; as fotos vizinhas discordam entre si; partes finas,
  como os pés de metal, somem; e faltam partes que nenhuma foto registrou.
- **Vidro.** Reflexo e refração dependem do que está em volta.
- **Animação.** Cada pose precisa de um novo conjunto de fotos ([NPCs](04-ideias-futuras.md#npcs-e-multidões)).
- **Vista de baixo.** O atlas atual só cobre a metade de cima.
- **Ray tracing.** O raio encontra um retângulo, então sombras e reflexos exigem truques extras.
- **Objeto único ou simples.** Sem repetição, o ganho é pequeno ou nenhum.

## Suavização de bordas (antialiasing)

Sem ela, cada pixel é tudo ou nada, e canos mais finos que um pixel cintilam ao longe.

- **MSAA:** testa vários pontos dentro de cada pixel. Como a borda do impostor está dentro da foto,
  ele precisa do *alpha to coverage*: o alfa diz quantos pontos ficam cobertos.
- **FXAA:** procura bordas na imagem pronta e as mistura. É mais leve, mas borra um pouco.
- **TAA:** mistura com os quadros anteriores. Mais complexo e pode deixar rastro. Não foi usado.

## Shader e atlas: por que só um precisa ser "compilado"

Shader é um programa que roda na placa de vídeo. No PC, cada placa e driver tem a sua própria
linguagem, então o jogo traduz os shaders na máquina do jogador e guarda o resultado. É a tela de
"compilando shaders", que pode voltar quando o driver ou o jogo é atualizado. Em console, o hardware é
conhecido e eles já vão prontos.

O atlas é só imagem, igual para qualquer placa. Por isso pode ir pronto com o jogo.
