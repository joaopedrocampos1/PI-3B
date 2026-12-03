# Perguntas de negócio da Fase I no recorte (#63)

Respostas às perguntas P1 a P5 (`docs/perguntas-negocio.md`) no recorte de 10 mil
vértices (`data/recorte_n10000.txt`, #59), a instância "grafo completo" do protocolo.
São os números da Seção 5 do artigo (`docs/artigo/artigo.tex`). Todos saem da CLI,
com a lista de adjacência; com a matriz, as saídas são idênticas.

O log de cada comando vai para um arquivo à parte (`--log`), para não misturar estas
execuções com as da bateria em `results/execucoes.csv`.

## P1: mundo pequeno (graus de separação, #17)

```bash
./bin/grafos --input data/recorte_n10000.txt --algo separacao \
             --output results/exemplos/separacao_recorte --log /tmp/p.csv
```

| Medida | Recorte | Grafo completo (`results/separacao.md`) |
|---|---|---|
| Influenciadores (1% com mais seguidores) | 100 (≥ 337 seguidores) | 817 (≥ 209 seguidores) |
| Perfis comuns sorteados (semente 2026) | 1.000 | 1.000 |
| Distância média geral da rede, a partir dos perfis | 3,32 saltos | 4,87 saltos |
| Perfil comum → influenciador mais próximo | 1,10 saltos | 1,38 saltos |
| Perfil comum → todos os influenciadores alcançados | 2,36 saltos | 3,60 saltos |
| Perfis que não alcançam nenhum influenciador | 39 (3,9%) | 184 (18,4%) |
| Diâmetro estimado (maior excentricidade dos perfis) | 9 | 11 |

Histograma do recorte (`separacao_recorte_histograma.csv`):

| Saltos | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
|---|---|---|---|---|---|---|---|---|---|
| Pares (perfil, vértice) | 37.463 | 1.217.072 | 4.737.074 | 2.857.635 | 636.506 | 67.876 | 6.024 | 623 | 23 |
| Perfis pelo influenciador mais próximo | 878 | 74 | 8 | 1 | 0 | 0 | 0 | 0 | 0 |

São 9.560.296 pares alcançáveis: 62,7% a no máximo 3 saltos e 92,6% a no máximo 4.

## P2: alcance máximo de uma campanha

A publicação anda no sentido contrário ao de "seguir": quem segue B vê o que B publica.
O alcance de uma campanha iniciada por B é, portanto, um BFS no **grafo transposto**
(arestas invertidas). A origem é a semente do recorte, 307642294.

```bash
awk '/^#/ {next} NF == 2 {print $2, $1}' data/recorte_n10000.txt > /tmp/recorte_transposto.txt
./bin/grafos --input /tmp/recorte_transposto.txt --algo bfs --source 307642294 --log /tmp/p.csv
```

| Medida | Valor |
|---|---|
| Alcançados | 9.587 de 10.000 (95,87%) |
| Excentricidade da origem (saltos até o último alcançado) | 6 |
| Distância média | 2,71 saltos |
| Por salto | 1: 171; 2: 3.569; 3: 4.794; 4: 986; 5: 60; 6: 6 |
| Nunca recebem a campanha | 413 (4,13%) |

Dos 413, 370 não seguem ninguém dentro do recorte, então nada chega até eles. A
contagem foi conferida por um BFS independente em Python sobre o arquivo original.

## P3: câmaras de eco e retroalimentação (#19, #18)

```bash
./bin/grafos --input data/recorte_n10000.txt --algo ciclos --log /tmp/p.csv
./bin/grafos --input data/recorte_n10000.txt --algo componentes --log /tmp/p.csv
```

- **Há ciclos.** A DFS classifica as 376.035 arestas em 9.988 de árvore, 226.800 de
  retorno, 124.854 de avanço e 14.393 cruzadas. O primeiro ciclo achado é
  12 → 13 → 12: dois usuários que se seguem.
- **Componentes fortemente conexos:** 420. O gigante tem 9.563 vértices (95,63%); os
  outros são um de 8, um de 3, nove de 2 e 408 unitários.
- **Componentes fracamente conexos:** 1, com os 10.000 vértices (o recorte foi tirado
  por um BFS sem sentido).

## P4: polarização (bipartição, #20)

```bash
./bin/grafos --input data/recorte_n10000.txt --algo bipartido --log /tmp/p.csv
```

**Não é bipartido.** Certificado: o triângulo 12 – 13 – 291.

## P5: usuários e conexões críticos (Tarjan, #21)

```bash
./bin/grafos --input data/recorte_n10000.txt --algo articulacao --log /tmp/p.csv
```

- **47 pontes**, e o recorte tem exatamente 47 vértices de grau 1 na visão
  simetrizada: toda ponte liga um usuário com um único contato ao resto da rede.
- **9 vértices de articulação.** O de maior impacto, 152435436, desliga 10 vértices
  (em 10 pedaços): nenhuma remoção isolada desliga mais que 10 vértices, 0,1% da rede.

| Vértice | Vértices desligados do maior pedaço | Pedaços |
|---|---|---|
| 152435436 | 10 | 10 |
| 123684709 | 9 | 10 |
| 344966590 | 7 | 8 |
| 53685618 | 6 | 6 |
| 24542441 | 5 | 5 |
| 15070932 | 5 | 6 |
| 105150583 | 4 | 5 |
| 306445007 | 4 | 5 |
| 345569115 | 3 | 4 |
