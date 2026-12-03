# Bateria da Fase II: resultados (#71)

Material para a #72 (perguntas de negócio e seções do artigo da Fase II). Todo número
abaixo sai dos arquivos versionados nesta pasta; tempo e memória são médias da
`resumo.csv`, sem a execução 1 (aquecimento).

## Como foi feita

Mesmo protocolo da Fase I (#26): as 12 amostras (N = 100, 250, 500 e 1.000, três
sementes) e o recorte de 10 mil vértices, com lista e com matriz, cada configuração
11 vezes seguidas.

| Algoritmo | Grafo usado | Origem |
|---|---|---|
| `dijkstra` | com peso 1 / (1 + contatos em comum), no sentido da propagação (#65) | a semente da instância, como a BFS |
| `clique` | visão recíproca (só quem se segue mutuamente), limite de 60 s | — |
| `clique-gulosa` | visão recíproca, partindo de todos os vértices | — |

São 78 configurações e 858 execuções. Reproduzir:

```bash
python3 scripts/bateria.py --fase 2     # ~35 s; grava results/fase2/
python3 scripts/graficos.py --fase 2    # resumo.csv e figs/
```

A máquina está em `maquina.txt` (Intel Core i5-9300H, 15 GB, GCC 16.2). **Não é a
mesma da bateria da Fase I** (`results/maquina.txt`): compare tempos absolutos entre
as fases com cuidado; razões (matriz / lista, gulosa / exata) se transferem.

## Resultados

**Nenhuma configuração falhou** (`inviaveis.csv` vazio) e **nenhuma clique exata estourou
o limite de tempo** (`limite_tempo.csv` vazio).

### Dijkstra (`figs/tempo.png`, `figs/memoria.png`)

| N | Tempo lista (ms) | Tempo matriz (ms) | Memória lista (KB) | Memória matriz (KB) | Matriz / lista (memória) |
|---|---|---|---|---|---|
| 100 | 0,024 | 0,024 | 36,2 | 47,6 | 1,3 |
| 250 | 0,059 | 0,079 | 103,9 | 267,8 | 2,6 |
| 500 | 0,145 | 0,194 | 230,9 | 1.039,4 | 4,5 |
| 1.000 | 0,323 | 0,528 | 551,6 | 4.094,4 | 7,4 |
| recorte (10.000) | 5,05 | 13,32 | 7.379,9 | 403.665,3 | 54,7 |

- Com lista, o tempo acompanha a referência O((V + E) log V) do heap binário.
- A matriz com peso guarda um `float` por par (#64): no recorte, cerca de 400 MB, 54,7
  vezes a lista, e o Dijkstra fica 2,6 vezes mais lento. Ao contrário da matriz de
  bits da Fase I, a matriz com peso perde da lista **em todos os tamanhos**, porque
  cada célula ocupa 32 bits em vez de 1.

### Clique Máxima: exata x gulosa (`figs/clique.png`)

| N | Exata lista (ms) | Gulosa lista (ms) | Exata matriz (ms) | Gulosa matriz (ms) |
|---|---|---|---|---|
| 100 | 0,056 | 0,135 | 0,030 | 0,050 |
| 250 | 0,175 | 0,527 | 0,089 | 0,170 |
| 500 | 0,200 | 0,804 | 0,144 | 0,280 |
| 1.000 | 0,470 | 1,626 | 0,336 | 0,587 |
| recorte (10.000) | 4,45 | 17,84 | 5,33 | 8,72 |

Tamanho das cliques (`qualidade_clique.csv`):

| Instância | Exata | Gulosa | Gulosa / exata |
|---|---|---|---|
| 11 das 12 amostras | 5 a 20 | igual à exata | 1,00 |
| amostra 9487272, N = 1.000 | 10 | 9 | 0,90 |
| recorte (10.000) | 27 | 26 | 0,96 |

- Qualidade média da gulosa: 0,99 (acertou em 11 das 13 instâncias).
- Lista e matriz deram exatamente as mesmas cliques nas 13 instâncias.
- **A exata não só terminou em todas as instâncias como foi mais rápida que a gulosa**
  (no recorte, 4,45 ms contra 17,84 ms com lista). Dois motivos:
  - a visão recíproca é muito esparsa, e o limitante por coloração (MCQ, #67) poda
    quase tudo: no recorte, a busca exata visitou 79 nós, contra 46.844 da gulosa;
  - a gulosa da CLI (#69) parte de todos os vértices, então faz trabalho proporcional
    a V mesmo quando a clique é pequena.
- A maior câmara de eco perfeita do recorte tem **27 perfis** que se seguem
  mutuamente.

## Para a discussão no artigo

- O enunciado prevê força bruta/backtracking em subgrafos, por ser um problema
  NP-difícil. Nesta rede, o pior caso não aparece: a esparsidade da visão recíproca
  deixa a busca exata viável até o recorte inteiro. O limite de tempo não foi
  atingido em nenhuma instância, e por isso não há um "N máximo" em que a exata para
  de terminar dentro do protocolo.
- Com isso, a heurística não compensa aqui: é mais lenta e erra por um vértice em 2
  das 13 instâncias. Ela seria a alternativa em grafos mais densos, em que a busca
  exata explode.
