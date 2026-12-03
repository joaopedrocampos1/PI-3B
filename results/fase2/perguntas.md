# Perguntas de negócio da Fase II no recorte (#72)

Respostas às duas perguntas do estudo de caso no recorte de 10 mil vértices
(`data/recorte_n10000.txt`). São os números da Seção 6 do artigo
(`docs/artigo/artigo.tex`). Os dois scripts rodam a CLI e conferem o resultado dela de
forma independente, em Python.

## Qual o caminho de influência de menor atrito, e como ele se compara ao do BFS?

```bash
python3 scripts/caminhos.py --input data/recorte_n10000.txt --source 307642294
```

O Dijkstra parte da semente do recorte, no grafo com peso no sentido da propagação
(#65). O BFS de comparação anda no mesmo sentido.

| Medida | Valor |
|---|---|
| Alcançados, fora a origem | 9.586 (os mesmos no Dijkstra e no BFS) |
| Saltos médios no caminho de menos saltos (BFS) | 2,71 |
| Saltos médios no caminho de menor atrito (Dijkstra) | 3,73 |
| Atrito médio do caminho de menor atrito | 0,0899 |
| Atrito médio do melhor caminho de menos saltos | 0,1105 (1,23 vez) |

Saltos a mais no caminho de menor atrito, em relação ao mínimo:

| Saltos a mais | 0 | +1 | +2 | +3 | +4 |
|---|---|---|---|---|---|
| Usuários | 2.340 (24,4%) | 4.921 (51,3%) | 2.097 (21,9%) | 209 (2,2%) | 19 (0,2%) |

O "melhor caminho de menos saltos" é o de menor atrito entre todos os que usam o
número mínimo de saltos (programação dinâmica sobre as camadas do BFS). É o que a
campanha pagaria se insistisse em chegar com o menor número de repasses.

Exemplo, o usuário em que insistir no menor número de saltos custa mais caro
(14719129):

- **Menor atrito:** 5 saltos, atrito 0,0324:
  307642294 → 5442012 → 3359851 → 10350 → 610533 → 14719129.
- **Menos saltos:** 3 saltos, atrito 1,0608, 33 vezes mais.

Conferência: um Dijkstra independente (heapq), com os custos recalculados pelo modelo
1 / (1 + c), alcança os mesmos 9.587 vértices e dá as mesmas distâncias que a CLI,
com tolerância de 10⁻⁵ (a CLI guarda os custos em `float`).

## Onde estão as câmaras de eco perfeitas, de que tamanho e quantas são?

```bash
python3 scripts/camaras_eco.py --input data/recorte_n10000.txt --minimo 10
```

Câmara de eco perfeita = clique na visão recíproca (todos se seguem mutuamente). A
visão recíproca do recorte tem 8.858 perfis com algum par mútuo e 91.863 pares
mútuos.

| Medida | Valor |
|---|---|
| Tamanho da maior (ω, da CLI) | **27 perfis** |
| Cliques máximas (de 27) distintas | **8** |
| Perfis em alguma das 8 / em todas as 8 | 30 / 24 |
| Câmaras maximais com pelo menos 10 perfis | 44.981 |

As 8 cliques máximas compartilham 24 perfis: são variações de um único núcleo denso,
e não 8 grupos separados. Câmaras maximais por tamanho:

| Perfis | 10 | 11 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 27 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Câmaras | 10.082 | 8.358 | 6.545 | 4.562 | 3.203 | 2.667 | 2.165 | 1.662 | 1.348 | 922 | 846 | 798 | 685 | 552 | 322 | 136 | 120 | 8 |

Conferência: a maior clique achada pela contagem (Bron–Kerbosch com pivô, no 26-núcleo
da visão recíproca) tem 27 perfis, como a da CLI, e a clique da CLI é uma das 8.

### Figura

```bash
python3 scripts/camaras_eco.py --input data/samples/bfs_9487272_n1000.txt \
        --figura results/fase2/figs/camara_eco.png
```

Desenhar 27 perfis e 351 pares deixa a figura ilegível. Por isso, a figura do artigo
usa a amostra `bfs_9487272_n1000`, cuja clique máxima tem 10 perfis (45 pares). Ela
também mostra a diferença entre os métodos: a gulosa achou ali outra câmara, de 9
perfis, com só 3 em comum com a máxima. A amostra tem 5 cliques máximas de 10 perfis.
