# 4. Ideias futuras

Salvar e comprimir o atlas já foi feito; o resto ainda não. Os números marcados com ~ são **estimativas**, não medições.

## Onde guardar o atlas

**O problema:** para tirar as fotos, é preciso abrir o modelo 3D. Abrir uma cadeira levou uns 2,2 s, quase tudo
lendo o 3D e as texturas em PNG. Com 1.000 modelos, um por vez, passaria de 35 minutos.

| Opção | Vantagem | Desvantagem |
|---|---|---|
| Gerar a cada abertura | não ocupa SSD | muito lento em jogo grande |
| Gerar uma vez e guardar | download menor | primeira abertura lenta |
| **Já ir com o jogo** | abre rápido e nem precisa ler o 3D | ocupa mais SSD |

**Conclusão:** ir com o jogo é o melhor padrão. O estúdio gera e comprime uma vez.

**Feito no demo:** gera uma vez, comprime e guarda ao lado do modelo. Falta carregar o atlas sem abrir o 3D,
que é de onde vem o ganho maior ([medições](03-medicoes.md#atlas-gerar-comprimir-e-ler)).

| Por modelo | Sem compressão | Comprimido |
|---|---:|---:|
| 256 fotos de 128 px | 55,9 MB | 16,8 MB (medido) |
| 256 fotos de 64 px | ~14 MB | ~4 MB |

Mil modelos dariam ~4 a 17 GB. Objetos parecidos de todos os lados, como postes, precisam de menos fotos.

## Gerar as fotos na tela de loading da área

> Itens que aparecem em vários locais do mapa já vão com o jogo. Itens que só existem em um lugar não
> ficam no disco: ao entrar na área, durante o loading, o jogo tira as fotos rapidamente e deixa na
> memória. Ao sair, apaga.

**Avaliação:** é viável e barato: tirar as 256 fotos da cadeira levou cerca de 0,1 s. Fotografar é a parte rápida; o lento é ler o 3D e as texturas,
que o loading já faria de qualquer forma.

- **Encaixa bem** em lugares fechados com loading na entrada: interiores, masmorras, fases.
- **Não serve para mundo aberto** visto de longe: o impostor é necessário *antes* de chegar à área.
- **Item único ganha pouco**, porque o ganho vem da repetição.
- **Fica sem compressão** na memória (56 MB em vez de 17), porque comprimir com qualidade leva uns 3 s por
  modelo. Um compressor rápido, rodando na própria GPU, resolveria.

### Regra combinada

| Item | O que fazer |
|---|---|
| Repetido pelo mapa todo | atlas no disco |
| Visto de longe em mundo aberto | atlas no disco |
| Repetido só em uma área com loading | gerar ao entrar, apagar ao sair |
| Único ou simples | sem atlas, só 3D simplificado |

## Streaming: apagar pela distância

Sair da tela não é motivo para apagar da memória: o jogador pode virar a câmera a qualquer momento. O
critério é a distância:

- **Longe:** só o atlas na memória.
- **Chegando perto:** o 3D carrega em segundo plano, antes de ser necessário.
- **Longe o bastante, sem cópias por perto:** o 3D sai da memória.

É aqui que o impostor economiza memória de verdade. Com 100 modelos como a cadeira e só 10 por perto,
seriam ~2,8 GB em vez de ~11 GB (atlas comprimido, texturas do 3D sem compressão).

## Cidade

| Distância | Técnica |
|---|---|
| Perto | 3D completo |
| Média | 3D simplificado |
| Longe | impostor |
| Quarteirões distantes | tudo junto em um objeto só (HLOD) |

- **Bons para impostor:** árvores, postes, bancos, carros parados, placas.
- **Prédios:** muitos são quase caixas; o 3D simplificado costuma ser melhor.
- **O desafio é a variedade:** cada modelo diferente precisa do seu próprio atlas.

## NPCs e multidões

O impostor funciona para pessoas distantes, mas precisa de ângulos **x poses**. Uma caminhada de 16 poses
com o atlas atual daria ~900 MB. Com 48 ângulos e fotos de 64 px, ~42 MB, ou ~13 MB comprimidos.

| Distância | Técnica | Como funciona |
|---|---|---|
| Perto | esqueleto (skinning) | ossos movem a malha; permite reagir e misturar movimentos |
| Média | animação em textura (VAT) | a posição dos vértices em cada pose fica em uma textura |
| Longe | impostor animado | uma foto por ângulo e pose |

- **A VAT é o melhor começo:** é simples, leve (~1,5 MB para 3 mil vértices e 30 poses) e funciona com instancing.
- **Para não parecerem clones:** cada pessoa começa em um ponto da animação e varia em cor, altura e velocidade.
- **O gargalo tende a ir para a CPU:** decidir, desviar e colidir. Quem está longe pode "pensar" menos vezes por segundo.
