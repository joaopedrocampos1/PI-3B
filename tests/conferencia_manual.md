# Conferência manual dos algoritmos (#13, antigo T22)

Validação cruzada: dois grafos pequenos, desenhados à mão, com a resposta de cada
algoritmo da Fase I calculada no papel. O programa precisa chegar exatamente aos
mesmos resultados, nas duas representações.

Os grafos estão em `tests/grafos/` no formato de edge list, e os IDs coincidem com os
índices internos (0..V-1), porque aparecem em ordem crescente no arquivo.

A conferência de cada algoritmo é automatizada em `tests/test_conferencia.c` assim
que ele é implementado. Quem implementar um algoritmo da tabela de status acrescenta
o caso correspondente nesse arquivo, usando o gabarito abaixo.

## Status

| Algoritmo | Issue | Conferência |
|---|---|---|
| BFS | #14 | ✅ automatizada em `test_conferencia.c` (G1 e G2, lista e matriz) |
| DFS iterativa | #15 | ✅ automatizada em `test_conferencia.c` (G1, lista e matriz; o gabarito não traz DFS para o G2) |
| Componentes conexos | #18 | ✅ automatizada em `test_conferencia.c` (G1 e G2, lista e matriz) |
| Detecção de ciclos | #19 | ✅ automatizada em `test_conferencia.c` (G1 e G2, lista e matriz) |
| Bipartição | #20 | ✅ automatizada em `test_conferencia.c` (G1 e G2, lista e matriz) |
| Pontes e articulação (Tarjan) | #21 | ✅ automatizada em `test_conferencia.c` (G1 e G2, lista e matriz) |
| Custo das arestas (Fase II) | #65 | ✅ automatizada em `test_conferencia.c` (G3, lista e matriz) |
| Dijkstra (Fase II) | #66 | ✅ automatizada em `test_conferencia.c` (G3, lista e matriz) |
| Clique Máxima exata (Fase II) | #67 | ✅ automatizada em `test_conferencia.c` (G4, lista e matriz) |
| Clique Máxima gulosa (Fase II) | #68 | ✅ automatizada em `test_conferencia.c` (G4, lista e matriz) |

## G1: 12 vértices, 12 arestas (`conferencia_g1.txt`)

Visão direcionada (A → B: A segue B):

```
   0 ──→ 1 ──→ 2 ──→ 3 ──→ 4 ──→ 5 ──→ 6 ──→ 7 ──→ 8
   ↑           │     ↑           │
   └───────────┘     └───────────┘
      2 → 0             5 → 3

   9 ──→ 10 ──→ 11
```

Arestas: 0→1, 1→2, 2→0, 2→3, 3→4, 4→5, 5→3, 5→6, 6→7, 7→8, 9→10, 10→11.
Nenhum par mútuo, então a visão simetrizada tem as mesmas 12 arestas, sem sentido.

### BFS, visão direcionada

| Origem | Distâncias (vértice: saltos) | Alcançados | Excentricidade | Distância média |
|---|---|---|---|---|
| 0 | 1:1, 2:2, 3:3, 4:4, 5:5, 6:6, 7:7, 8:8; 9, 10, 11 inalcançáveis | 9 | 8 | 36/8 = 4,5 |
| 2 | 0:1, 3:1, 1:2, 4:2, 5:3, 6:4, 7:5, 8:6 | 9 | 6 | 24/8 = 3,0 |
| 6 | 7:1, 8:2 | 3 | 2 | 1,5 |
| 8 | ninguém além dele (não segue ninguém) | 1 | 0 | 0 |
| 9 | 10:1, 11:2 | 3 | 2 | 1,5 |

Caminho mínimo de 0 até 8: 0 → 1 → 2 → 3 → 4 → 5 → 6 → 7 → 8 (8 saltos).

### BFS, visão simetrizada, a partir de 0

| Vértice | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9–11 |
|---|---|---|---|---|---|---|---|---|---|
| Distância | 1 | 1 | 2 | 3 | 3 | 4 | 5 | 6 | ∞ |
| Predecessor | 0 | 0 | 2 | 3 | 3 | 5 | 6 | 7 | — |

Alcançados: 9. Excentricidade: 6. Distância média: 25/8 = 3,125.
Caminho de 0 até 8: 0 → 2 → 3 → 5 → 6 → 7 → 8 (6 saltos).

### DFS iterativa, visão direcionada, a partir de 0

Com vizinhos em ordem crescente, a ordem de descoberta é 0, 1, 2, 3, 4, 5, 6, 7, 8.
Vértices 9, 10 e 11 não são alcançados a partir de 0.

### Componentes conexos, visão simetrizada

2 componentes: {0, 1, 2, 3, 4, 5, 6, 7, 8} (9 vértices) e {9, 10, 11} (3 vértices).

### Detecção de ciclos, visão direcionada

Há ciclos: 0 → 1 → 2 → 0 e 3 → 4 → 5 → 3. Na DFS a partir de 0, com vizinhos em
ordem crescente, as arestas de retorno são 2 → 0 e 5 → 3. O componente {9, 10, 11}
não tem ciclos.

### Bipartição, visão simetrizada

**Não é bipartido.** Ciclos ímpares: o triângulo 0–1–2 e o triângulo 3–4–5.
O componente {9, 10, 11}, sozinho, seria bipartido ({9, 11} e {10}).

### Pontes e vértices de articulação, visão simetrizada

- Pontes (6): {2, 3}, {5, 6}, {6, 7}, {7, 8}, {9, 10}, {10, 11}.
- Vértices de articulação (6): 2, 3, 5, 6, 7, 10.

Conferência: as arestas dos triângulos 0–1–2 e 3–4–5 não são pontes, porque cada uma
está em um ciclo. O vértice 4 não é articulação: sem ele, 3 e 5 continuam ligados.

## G2: 5 vértices, 5 arestas (`conferencia_g2.txt`)

```
   0 ──→ 1
   ↑     │
   │     ↓
   3 ←── 2
   │
   ↓
   4
```

Arestas: 0→1, 1→2, 2→3, 3→0, 3→4.

### BFS

- Direcionada, a partir de 0: 1:1, 2:2, 3:3, 4:4. Excentricidade 4.
- Simetrizada, a partir de 0: 1:1, 3:1, 2:2, 4:2. Excentricidade 2.

### Demais algoritmos

- **Componentes** (simetrizada): 1 componente com os 5 vértices.
- **Ciclos** (direcionada): há o ciclo 0 → 1 → 2 → 3 → 0; aresta de retorno 3 → 0.
- **Bipartição** (simetrizada): **bipartido**, lados {0, 2, 4} e {1, 3}.
- **Tarjan** (simetrizada): ponte {3, 4}; vértice de articulação 3.

# Fase II (#70)

Mesma ideia da Fase I: dois grafos pequenos, desenhados à mão, com a resposta
calculada no papel **antes** de rodar o programa. Os IDs coincidem com os índices
internos, como em G1 e G2.

## G3: 8 vértices, 22 arestas (`conferencia_g3.txt`)

Custo das arestas (#65) e Dijkstra (#66). Duas "turmas" ligadas pelo vértice 1:
{0, 1, 2, 3} e {1, 4, 5, 6}. Todos os pares ligados se seguem mutuamente, menos
dois: 4 segue 0 sem ser seguido de volta, e 6 segue 7 sem ser seguido de volta.

```
     2       3                     5       6 ──→ 7
      ╲     ╱                       ╲     ╱
       ╲   ╱                         ╲   ╱
         0 ═════════════ 1 ═════════════ 4
         ↑                                │
         └─────────── 4 segue 0 ──────────┘

   ═══  par que se segue mutuamente      ──→  A segue B, sem volta
   1 também é mútuo com 2, 3, 5 e 6 (está nas duas turmas)
```

Pares mútuos (10): 0–1, 0–2, 0–3, 1–2, 1–3, 1–4, 1–5, 1–6, 4–5, 4–6.
Sem volta (2): 4 → 0 e 6 → 7.

### Vizinhos na visão simetrizada

| Vértice | N(v) |
|---|---|
| 0 | 1, 2, 3, 4 |
| 1 | 0, 2, 3, 4, 5, 6 |
| 2 | 0, 1 |
| 3 | 0, 1 |
| 4 | 0, 1, 5, 6 |
| 5 | 1, 4 |
| 6 | 1, 4, 7 |
| 7 | 6 |

### Custo de cada aresta: custo = 1 / (1 + c), c = |N(A) ∩ N(B)| (+1 se mútuo)

| Par | N(A) ∩ N(B) | Mútuo? | c | Custo |
|---|---|---|---|---|
| 0–1 | {2, 3, 4} | sim | 4 | 1/5 |
| 1–4 | {0, 5, 6} | sim | 4 | 1/5 |
| 0–2 | {1} | sim | 2 | 1/3 |
| 0–3 | {1} | sim | 2 | 1/3 |
| 1–2 | {0} | sim | 2 | 1/3 |
| 1–3 | {0} | sim | 2 | 1/3 |
| 1–5 | {4} | sim | 2 | 1/3 |
| 1–6 | {4} | sim | 2 | 1/3 |
| 4–5 | {1} | sim | 2 | 1/3 |
| 4–6 | {1} | sim | 2 | 1/3 |
| 4 → 0 | {1} | não | 1 | 1/2 |
| 6 → 7 | {} | não | 0 | 1 |

Nos pares mútuos, as duas arestas têm o mesmo custo. Distribuição de c pelas 22
arestas da visão direcionada: c = 0 em 1, c = 1 em 1, c = 2 em 16 e c = 4 em 4;
20 arestas mútuas.

### Dijkstra a partir de 0, no sentido da propagação

A publicação anda de B para A quando A segue B, então o grafo com peso tem as
arestas ao contrário: 0 → 4 com custo 1/2 (porque 4 segue 0) e 7 → 6 com custo 1
(porque 6 segue 7); os pares mútuos valem nos dois sentidos.

| Vértice | Atrito | Anterior | Caminho | Repasses |
|---|---|---|---|---|
| 0 | 0 | — | 0 | 0 |
| 1 | 1/5 = 0,2 | 0 | 0 → 1 | 1 |
| 2 | 1/3 ≈ 0,333 | 0 | 0 → 2 | 1 |
| 3 | 1/3 ≈ 0,333 | 0 | 0 → 3 | 1 |
| 4 | 2/5 = 0,4 | 1 | 0 → 1 → 4 | 2 |
| 5 | 8/15 ≈ 0,533 | 1 | 0 → 1 → 5 | 2 |
| 6 | 8/15 ≈ 0,533 | 1 | 0 → 1 → 6 | 2 |
| 7 | ∞ (inalcançável) | — | — | — |

Alcançados: 7 (com a origem).

Conferência das escolhas:
- **4:** direto custaria 1/2 (1 repasse); por 1, custa 1/5 + 1/5 = 2/5 (2 repasses).
  O caminho de menor atrito tem **mais** repasses que o de menos saltos: é o caso
  que a pergunta de negócio da Fase II compara com o BFS da Fase I.
- **2 e 3:** direto custa 1/3; por 1, 1/5 + 1/3 = 8/15. Fica o direto.
- **5 e 6:** por 1, 1/5 + 1/3 = 8/15; por 4, 2/5 + 1/3 = 11/15. Fica o por 1.
- **7:** só tem aresta saindo (7 → 6); ninguém repassa nada para ele.

## G4: 10 vértices, 15 pares mútuos (`conferencia_g4.txt`)

Clique Máxima exata (#67) e gulosa (#68), na visão recíproca. Todos os pares do
arquivo se seguem mutuamente.

```
      6   7                         8   9
       ╲ ╱                           ╲ ╱
        4 ═════════════════════════════ 5
       ╱ ╲                           ╱ ╲
      0 ═══ 1                       2 ═══ 3

   0, 1, 2 e 3 são todos ligados entre si (0–2, 0–3, 1–2 e 1–3 não aparecem
   no desenho): é a clique de 4
```

Pares (15): os 6 de {0, 1, 2, 3}; 4–0, 4–1, 4–5, 4–6, 4–7; 5–2, 5–3, 5–8, 5–9.

Graus: 4 e 5 têm grau 5; 0, 1, 2 e 3, grau 4; 6, 7, 8 e 9, grau 1.

### Clique Máxima exata

**{0, 1, 2, 3}, 4 vértices**, a única de tamanho 4. Não existe clique de 5: os únicos
vértices de grau ≥ 4 são 0 a 5, e 4 não é vizinho de 2 nem de 3, como 5 não é de 0
nem de 1.

### Heurística gulosa, partindo de todos os vértices

Ordem dos inícios: grau decrescente, no empate o menor índice: 4, 5, 0, 1, 2, 3, 6,
7, 8, 9. A cada passo entra o candidato de maior grau entre os vizinhos de todos os
que já estão na clique.

| Início | 1º acréscimo (candidatos) | Candidatos restantes | Clique | Tamanho |
|---|---|---|---|---|
| 4 | 5 (0, 1, 5, 6, 7) | N(4) ∩ N(5) = {} | {4, 5} | 2 |
| 5 | 4 (2, 3, 4, 8, 9) | {} | {4, 5} | 2 |
| 0 | 4 (1, 2, 3, 4) | N(0) ∩ N(4) = {1} → 1 | {0, 1, 4} | 3 |
| 1 | 4 (0, 2, 3, 4) | {0} → 0 | {0, 1, 4} | 3 |
| 2 | 5 (0, 1, 3, 5) | {3} → 3 | {2, 3, 5} | 3 |
| 3 | 5 (0, 1, 2, 5) | {2} → 2 | {2, 3, 5} | 3 |
| 6, 7 | 4 | {} | {6, 4}, {7, 4} | 2 |
| 8, 9 | 5 | {} | {8, 5}, {9, 5} | 2 |

Resultado da gulosa: **{0, 1, 4}, 3 vértices** (a primeira de tamanho 3, a partir
do início 0). Ela erra por um vértice: em todo início dentro de {0, 1, 2, 3}, o
primeiro passo escolhe 4 ou 5, de grau 5, que não fazem parte da clique máxima.
Qualidade: 3 / 4 = 0,75.

