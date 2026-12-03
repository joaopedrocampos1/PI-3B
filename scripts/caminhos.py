#!/usr/bin/env python3
"""Caminho de menor atrito x caminho de menos saltos (#72).

Pergunta da Fase II: qual é o caminho de influência de menor atrito para uma
campanha, e como ele se compara ao caminho mais curto em saltos do BFS?

Roda o Dijkstra da CLI (#66) a partir de --source, no grafo com peso no
sentido da propagação (#65), e compara, para cada usuário alcançado:

  - saltos: os do caminho de menor atrito (seguindo os predecessores da CLI)
    contra o mínimo possível, de um BFS no mesmo sentido;
  - atrito: o do Dijkstra contra o menor atrito possível entre os caminhos de
    menos saltos (programação dinâmica sobre as camadas do BFS). É o que a
    campanha pagaria se insistisse no menor número de repasses.

Também confere a CLI de forma independente: refaz os custos pelo modelo
1 / (1 + c) e um Dijkstra com heapq, e compara as distâncias.

Uso, a partir de qualquer pasta:
  python3 scripts/caminhos.py [--input data/recorte_n10000.txt] [--source 307642294]

Só biblioteca padrão. Como os demais scripts, é ferramental de análise, e não
algoritmo do núcleo (RNF01).
"""

import heapq
import os
import subprocess
import sys
import tempfile
from collections import defaultdict, deque

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from comum import GRAFOS, compilar, ir_para_raiz  # noqa: E402

PADRAO = {"input": "data/recorte_n10000.txt", "source": "307642294"}
TOLERANCIA = 1e-5   # a CLI guarda os custos em float


def ler_argumentos(argv):
    op = dict(PADRAO)
    i = 0
    while i < len(argv):
        nome = argv[i]
        if nome in ("-h", "--help"):
            print(__doc__)
            sys.exit(0)
        if nome.startswith("--") and "=" in nome:
            nome, valor = nome.split("=", 1)
            i += 1
        elif i + 1 < len(argv):
            valor = argv[i + 1]
            i += 2
        else:
            sys.exit(f"erro: {nome} precisa de um valor")
        if nome[2:] not in op:
            sys.exit(f"erro: opção desconhecida: {nome}")
        op[nome[2:]] = valor
    if not op["source"].isdigit():
        sys.exit(f"erro: --source precisa ser um ID, não '{op['source']}'")
    op["source"] = int(op["source"])
    return op


def dijkstra_da_cli(instancia, origem):
    """{vértice: (atrito, anterior ou None)} dos alcançados."""
    with tempfile.TemporaryDirectory() as tmp:
        saida = os.path.join(tmp, "dijkstra.csv")
        r = subprocess.run(
            [GRAFOS, "--input", instancia, "--algo", "dijkstra", "--source", str(origem),
             "--output", saida, "--log", os.path.join(tmp, "log.csv")],
            stdout=subprocess.DEVNULL,
        )
        if r.returncode != 0:
            sys.exit(f"erro: {GRAFOS} --algo dijkstra terminou com o código {r.returncode}")
        res = {}
        with open(saida) as f:
            next(f)
            for linha in f:
                v, atrito, anterior = linha.strip().split(",")
                res[int(v)] = (float(atrito), int(anterior) if anterior else None)
        return res


def ler_grafo(instancia):
    """Quem cada um segue, e o círculo (visão simetrizada) de cada um."""
    segue = defaultdict(set)
    circulo = defaultdict(set)
    with open(instancia) as f:
        for linha in f:
            partes = linha.split()
            if len(partes) == 2 and not linha.startswith("#"):
                a, b = int(partes[0]), int(partes[1])
                if a != b:
                    segue[a].add(b)
                    circulo[a].add(b)
                    circulo[b].add(a)
    return segue, circulo


def main():
    op = ler_argumentos(sys.argv[1:])
    ir_para_raiz()
    compilar()
    s = op["source"]

    cli = dijkstra_da_cli(op["input"], s)
    segue, circulo = ler_grafo(op["input"])

    # Propagação: "a segue b" leva a publicação de b até a, com custo 1 / (1 + c).
    repassa = defaultdict(list)
    for a, seguidos in segue.items():
        for b in seguidos:
            c = len(circulo[a] & circulo[b]) + (1 if a in segue.get(b, ()) else 0)
            repassa[b].append((a, 1.0 / (1 + c)))

    # Conferência: Dijkstra independente.
    dist = {s: 0.0}
    heap = [(0.0, s)]
    while heap:
        d, u = heapq.heappop(heap)
        if d > dist[u]:
            continue
        for w, custo in repassa[u]:
            if d + custo < dist.get(w, float("inf")):
                dist[w] = d + custo
                heapq.heappush(heap, (d + custo, w))
    divergem = [v for v in dist if v not in cli or abs(cli[v][0] - dist[v]) > TOLERANCIA * max(1, dist[v])]
    confere = not divergem and len(dist) == len(cli)

    # Menos saltos (BFS) e o menor atrito entre os caminhos de menos saltos.
    saltos = {s: 0}
    camadas = [[s]]
    fila = deque([s])
    while fila:
        u = fila.popleft()
        for w, _ in repassa[u]:
            if w not in saltos:
                saltos[w] = saltos[u] + 1
                if saltos[w] == len(camadas):
                    camadas.append([])
                camadas[saltos[w]].append(w)
                fila.append(w)
    atrito_bfs = {s: 0.0}
    for camada in camadas:
        for u in camada:
            for w, custo in repassa[u]:
                if saltos[w] == saltos[u] + 1:
                    novo = atrito_bfs[u] + custo
                    if novo < atrito_bfs.get(w, float("inf")):
                        atrito_bfs[w] = novo

    def saltos_dijkstra(v):
        n = 0
        while cli[v][1] is not None:
            v = cli[v][1]
            n += 1
        return n

    alvos = [v for v in cli if v != s]
    sd = {v: saltos_dijkstra(v) for v in alvos}
    extra = defaultdict(int)
    for v in alvos:
        extra[sd[v] - saltos[v]] += 1
    media = lambda xs: sum(xs) / len(xs)   # noqa: E731
    atrito_dij = media([cli[v][0] for v in alvos])
    atrito_min_saltos = media([atrito_bfs[v] for v in alvos])

    print(f"{op['input']}, origem {s}")
    print(f"  conferência independente do Dijkstra: {'confere' if confere else 'NÃO CONFERE'} "
          f"({len(dist)} alcançados aqui, {len(cli)} na CLI)")
    print(f"  alcançados, fora a origem: {len(alvos)}")
    print(f"  saltos médios: menos saltos (BFS) {media([saltos[v] for v in alvos]):.3f}, "
          f"menor atrito (Dijkstra) {media(list(sd.values())):.3f}")
    print("  saltos a mais no caminho de menor atrito:")
    for k in sorted(extra):
        print(f"    +{k}: {extra[k]} ({100 * extra[k] / len(alvos):.1f}%)")
    print(f"  atrito médio: menor atrito {atrito_dij:.4f}; melhor caminho de menos saltos "
          f"{atrito_min_saltos:.4f} ({atrito_min_saltos / atrito_dij:.2f} vezes)")

    # Exemplo: o usuário em que insistir no menor número de saltos custa mais.
    v = max(alvos, key=lambda x: (atrito_bfs[x] - cli[x][0], -x))
    caminho = [v]
    while cli[caminho[-1]][1] is not None:
        caminho.append(cli[caminho[-1]][1])
    caminho.reverse()
    print(f"  exemplo, até {v}:")
    print(f"    menor atrito: {len(caminho) - 1} saltos, atrito {cli[v][0]:.4f}: "
          + " -> ".join(map(str, caminho)))
    print(f"    menos saltos: {saltos[v]} saltos, atrito {atrito_bfs[v]:.4f}")

    if not confere:
        sys.exit(1)


if __name__ == "__main__":
    main()
