#!/usr/bin/env python3
"""Câmaras de eco perfeitas: quantas são e onde estão (#72).

Uma câmara de eco perfeita é uma clique na visão recíproca: um grupo em que
todos se seguem mutuamente. O programa em C (#67) acha UMA clique máxima e o
tamanho dela, ω. Este script responde à pergunta que vem depois, "quantas o
recorte tem", contando:

  - as cliques máximas: todas as de tamanho ω, não só a que a CLI devolve;
  - as câmaras maximais (que não cabem numa maior) com pelo menos --minimo
    perfis, por tamanho.

A contagem é Bron–Kerbosch com pivô, depois de reduzir o grafo ao (k-1)-núcleo
(quem tem menos de k-1 contatos mútuos não cabe numa clique de k). Ela também
confere a CLI de forma independente: a maior clique achada aqui tem de ter
exatamente ω vértices.

Com --figura, desenha a clique máxima que a CLI achou, só ela, com os perfis em
círculo, e marca os que também estão na clique da heurística gulosa (#68).

Uso, a partir de qualquer pasta:
  python3 scripts/camaras_eco.py [--input data/recorte_n10000.txt] [--minimo 10]
  python3 scripts/camaras_eco.py --input data/samples/bfs_9487272_n1000.txt \\
          --figura results/fase2/figs/camara_eco.png

A contagem só usa a biblioteca padrão; a figura requer matplotlib. Como os
demais scripts, isto é ferramental de análise, e não algoritmo do núcleo
(RNF01).
"""

import os
import subprocess
import sys
import tempfile
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from comum import GRAFOS, compilar, ir_para_raiz  # noqa: E402

PADRAO = "data/recorte_n10000.txt"


def ler_argumentos(argv):
    op = {"input": PADRAO, "minimo": 10, "figura": None}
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
        chave = nome[2:]
        if chave not in op:
            sys.exit(f"erro: opção desconhecida: {nome}")
        op[chave] = valor
    try:
        op["minimo"] = int(op["minimo"])
    except ValueError:
        sys.exit(f"erro: --minimo precisa ser um inteiro, não '{op['minimo']}'")
    if op["minimo"] < 2:
        sys.exit("erro: --minimo precisa ser pelo menos 2")
    return op


def clique_da_cli(instancia, algo):
    """Roda a CLI e devolve os IDs da clique que ela achou, na ordem da saída."""
    with tempfile.TemporaryDirectory() as tmp:
        saida = os.path.join(tmp, "clique.txt")
        r = subprocess.run(
            [GRAFOS, "--input", instancia, "--algo", algo, "--output", saida,
             "--log", os.path.join(tmp, "log.csv")],
            stdout=subprocess.DEVNULL,
        )
        # código 3: a clique exata parou no limite de tempo (não é a máxima)
        if r.returncode != 0:
            sys.exit(f"erro: {GRAFOS} --algo {algo} terminou com o código {r.returncode}")
        with open(saida) as f:
            return [int(linha) for linha in f.read().split()[1:]]   # pula o cabeçalho


def visao_reciproca(instancia):
    """{u, v} existe se u segue v e v segue u."""
    segue = defaultdict(set)
    with open(instancia) as f:
        for linha in f:
            partes = linha.split()
            if len(partes) == 2 and not linha.startswith("#"):
                a, b = int(partes[0]), int(partes[1])
                if a != b:
                    segue[a].add(b)
    adj = defaultdict(set)
    for a, seguidos in segue.items():
        for b in seguidos:
            if a in segue.get(b, ()):
                adj[a].add(b)
                adj[b].add(a)
    return adj


def nucleo(adj, k):
    """Subgrafo em que todo vértice tem pelo menos k vizinhos (k-núcleo)."""
    g = {v: set(viz) for v, viz in adj.items()}
    fila = [v for v in g if len(g[v]) < k]
    while fila:
        v = fila.pop()
        if v not in g:
            continue
        for w in g.pop(v):
            if w in g:
                g[w].discard(v)
                if len(g[w]) < k:
                    fila.append(w)
    return g


def cliques_maximais(adj, minimo):
    """Todas as cliques maximais com pelo menos `minimo` vértices
    (Bron–Kerbosch com pivô, iterativo)."""
    g = nucleo(adj, minimo - 1)
    achadas = []
    pilha = [(frozenset(), set(g), set())]
    while pilha:
        r, p, x = pilha.pop()
        if len(r) + len(p) < minimo:
            continue
        if not p and not x:
            achadas.append(r)
            continue
        pivo = max(p | x, key=lambda v: len(p & g[v]))
        for v in sorted(p - g[pivo]):
            pilha.append((r | {v}, p & g[v], x & g[v]))
            p = p - {v}
            x = x | {v}
    return achadas


def desenhar(clique, gulosa, instancia, caminho):
    import math

    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    # Mesma paleta de scripts/graficos.py.
    azul, laranja, tinta, tinta_2, aresta = "#2a78d6", "#eb6834", "#0b0b0b", "#52514e", "#c9c8c3"
    k = len(clique)
    em_comum = set(clique) & set(gulosa)
    ordem = sorted(clique, key=lambda v: (v not in em_comum, v))   # os em comum juntos
    pos = {v: (math.cos(math.pi / 2 - 2 * math.pi * i / k), math.sin(math.pi / 2 - 2 * math.pi * i / k))
           for i, v in enumerate(ordem)}

    fig, ax = plt.subplots(figsize=(4.6, 4.6), dpi=200)
    for i, u in enumerate(ordem):
        for w in ordem[i + 1:]:
            ax.plot(*zip(pos[u], pos[w]), color=aresta, linewidth=0.8, zorder=1)
    for v in ordem:
        cor = laranja if v in em_comum else azul
        ax.scatter(*pos[v], s=260, color=cor, edgecolor="white", linewidth=1.5, zorder=2)
        x, y = pos[v]
        lado = "left" if x > 0.3 else "right" if x < -0.3 else "center"
        ax.annotate(str(v), (x * 1.12, y * 1.12), ha=lado, va="center", fontsize=6.5, color=tinta)

    ax.scatter([], [], s=60, color=azul, label="só na clique máxima (exata)")
    ax.scatter([], [], s=60, color=laranja, label=f"também na clique da gulosa ({len(gulosa)} perfis)")
    ax.legend(loc="lower center", bbox_to_anchor=(0.5, -0.1), ncol=1, frameon=False, fontsize=7,
              labelcolor=tinta_2)
    nome = os.path.basename(instancia).replace(".txt", "")
    ax.set_title(f"Câmara de eco perfeita: {k} perfis, {k * (k - 1) // 2} pares mútuos\n({nome})",
                 fontsize=8.5, color=tinta, loc="center")
    ax.set_xlim(-1.6, 1.6)
    ax.set_ylim(-1.3, 1.3)
    ax.set_aspect("equal")
    ax.axis("off")
    os.makedirs(os.path.dirname(caminho) or ".", exist_ok=True)
    fig.savefig(caminho, bbox_inches="tight")
    plt.close(fig)


def main():
    op = ler_argumentos(sys.argv[1:])
    ir_para_raiz()
    compilar()

    exata = clique_da_cli(op["input"], "clique")
    omega = len(exata)
    adj = visao_reciproca(op["input"])
    pares = sum(len(v) for v in adj.values()) // 2

    minimo = min(op["minimo"], omega)
    maximais = cliques_maximais(adj, minimo)
    por_tamanho = defaultdict(int)
    for c in maximais:
        por_tamanho[len(c)] += 1
    maximas = [c for c in maximais if len(c) == omega]
    maior = max(por_tamanho) if por_tamanho else 0

    print(f"{op['input']}: {len(adj)} perfis com algum par mútuo, {pares} pares mútuos")
    print(f"  clique máxima da CLI (ω): {omega} perfis")
    print(f"  conferência independente: a maior clique achada aqui tem {maior} "
          f"({'confere' if maior == omega else 'NÃO CONFERE'})")
    print(f"  cliques máximas (tamanho {omega}): {len(maximas)}")
    if maximas:
        uniao, comum = set().union(*maximas), set.intersection(*map(set, maximas))
        print(f"    perfis em alguma delas: {len(uniao)}; em todas: {len(comum)}")
        print(f"    a da CLI está entre elas: {'sim' if frozenset(exata) in maximas else 'não'}")
    print(f"  câmaras maximais com pelo menos {minimo} perfis: {len(maximais)}")
    for t in sorted(por_tamanho):
        print(f"    {t:3d} perfis: {por_tamanho[t]}")

    if op["figura"]:
        gulosa = clique_da_cli(op["input"], "clique-gulosa")
        desenhar(exata, gulosa, op["input"], op["figura"])
        print(f"  figura: {op['figura']} (gulosa: {len(gulosa)} perfis, "
              f"{len(set(exata) & set(gulosa))} em comum com a máxima)")

    if maior != omega:
        sys.exit(1)


if __name__ == "__main__":
    main()
