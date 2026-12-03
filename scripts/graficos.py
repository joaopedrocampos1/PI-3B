#!/usr/bin/env python3
"""Gráficos e resumo da bateria de testes (#28), a partir de results/log.csv.

Segue o protocolo da Metodologia do artigo (#26): a execução 1 de cada
configuração é o aquecimento e fica de fora; as três sementes de um mesmo N
são combinadas, e média e desvio padrão amostral saem das medições restantes.

Gera:
  results/figs/tempo.png    tempo x |V|+|E|, um painel por algoritmo, lista e
                            matriz, contra a referência O(V+E)
  results/figs/memoria.png  memória de lista e matriz por tamanho de instância
  results/resumo.csv        média e desvio de tempo e memória por configuração

Uso, a partir de qualquer pasta:
  python3 scripts/graficos.py [results/log.csv]

Fase II (#71), a partir de results/fase2/log.csv e qualidade_clique.csv:
  python3 scripts/graficos.py --fase 2 [results/fase2/log.csv]
gera, em results/fase2/:
  figs/tempo.png    Dijkstra contra a referência O((V+E) log V), clique exata
                    e clique gulosa, lista e matriz
  figs/clique.png   exata x gulosa: tempo por N e qualidade (tamanho achado
                    pela gulosa / tamanho máximo)
  figs/memoria.png  lista x matriz no Dijkstra (matriz com peso, #64) e na
                    clique exata (visão recíproca, sem peso)
  resumo.csv        média e desvio de tempo e memória por configuração

Requer matplotlib (no Ubuntu: sudo apt install python3-matplotlib).
"""

import csv
import math
import os
import statistics
import sys
from collections import defaultdict

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

RAIZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")


def ler_argumentos(argv):
    """[--fase 1|2] [log]; sem log, o da fase."""
    fase, resto, i = 1, [], 0
    while i < len(argv):
        if argv[i] == "--fase" and i + 1 < len(argv):
            fase, i = argv[i + 1], i + 2
            continue
        if argv[i].startswith("--fase="):
            fase = argv[i].split("=", 1)[1]
        else:
            resto.append(argv[i])
        i += 1
    if str(fase) not in ("1", "2"):
        sys.exit(f"erro: --fase aceita 1 ou 2, não '{fase}'")
    return int(fase), (resto[0] if resto else None)


FASE, _LOG_ARG = ler_argumentos(sys.argv[1:])
# A Fase II tem pasta própria, para não alterar os resultados da Fase I (#62).
PASTA = os.path.join(RAIZ, "results") if FASE == 1 else os.path.join(RAIZ, "results", "fase2")
LOG = _LOG_ARG or os.path.join(PASTA, "log.csv")
FIGS = os.path.join(PASTA, "figs")
RESUMO = os.path.join(PASTA, "resumo.csv")
QUALIDADE = os.path.join(PASTA, "qualidade_clique.csv")

# Paleta categórica validada (skill dataviz, slots 1 e 2) e tinta de texto.
COR = {"lista": "#2a78d6", "matriz": "#eb6834"}
MARCADOR = {"lista": "o", "matriz": "s"}
LINHA = {"lista": "-", "matriz": "--"}
TINTA = "#0b0b0b"
TINTA_2 = "#52514e"
GRADE = "#e4e3df"
REFERENCIA = "#8a8984"

ALGORITMOS = [
    ("bfs", "BFS"),
    ("dfs", "DFS"),
    ("componentes_fortes", "Componentes fortes"),
    ("componentes_fracos", "Componentes fracos"),
    ("ciclos", "Ciclos"),
    ("bipartido", "Bipartição"),
    ("articulacao", "Pontes e articulação"),
]
ESTRUTURAS = ["lista", "matriz"]


def ler_medicoes(caminho):
    """Agrupa as medições por (algoritmo, estrutura, N), sem o aquecimento."""
    grupos = defaultdict(list)
    with open(caminho, newline="") as f:
        for linha in csv.DictReader(f):
            if int(linha["execucao_num"]) == 1:
                continue
            chave = (linha["algoritmo"], linha["estrutura"], int(linha["N"]))
            grupos[chave].append(
                (int(linha["N"]) + int(linha["M"]), float(linha["tempo_ms"]), float(linha["memoria_kb"]))
            )
    return grupos


def resumir(grupos):
    """Média e desvio padrão amostral de cada configuração."""
    resumo = {}
    for chave, medicoes in grupos.items():
        tamanhos = [m[0] for m in medicoes]
        tempos = [m[1] for m in medicoes]
        memorias = [m[2] for m in medicoes]
        resumo[chave] = {
            "medicoes": len(medicoes),
            "v_mais_e": statistics.mean(tamanhos),
            "tempo_ms": statistics.mean(tempos),
            "tempo_desvio": statistics.stdev(tempos) if len(tempos) > 1 else 0.0,
            "memoria_kb": statistics.mean(memorias),
            "memoria_desvio": statistics.stdev(memorias) if len(memorias) > 1 else 0.0,
        }
    return resumo


def gravar_resumo(resumo):
    with open(RESUMO, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["algoritmo", "estrutura", "N", "medicoes", "v_mais_e_medio", "tempo_ms_medio",
                    "tempo_ms_desvio", "memoria_kb_media", "memoria_kb_desvio"])
        for (algo, est, n), r in sorted(resumo.items()):
            w.writerow([algo, est, n, r["medicoes"], f"{r['v_mais_e']:.1f}", f"{r['tempo_ms']:.4f}",
                        f"{r['tempo_desvio']:.4f}", f"{r['memoria_kb']:.1f}", f"{r['memoria_desvio']:.1f}"])


def estilo_eixo(ax):
    ax.grid(True, which="major", color=GRADE, linewidth=0.6)
    ax.set_axisbelow(True)
    for lado in ("top", "right"):
        ax.spines[lado].set_visible(False)
    for lado in ("left", "bottom"):
        ax.spines[lado].set_color(TINTA_2)
        ax.spines[lado].set_linewidth(0.6)
    ax.tick_params(colors=TINTA_2, labelsize=7, width=0.6)


def referencia(ax, xs, x0, y0, expoente, rotulo):
    """Reta de inclinação `expoente` em log-log, passando por (x0, y0)."""
    ys = [y0 * (x / x0) ** expoente for x in xs]
    ax.plot(xs, ys, color=REFERENCIA, linewidth=0.9, linestyle=":", zorder=1)
    ax.annotate(rotulo, (xs[-1], ys[-1]), xytext=(3, 0), textcoords="offset points",
                fontsize=6.5, color=TINTA_2, va="center")


def figura_tempo(resumo):
    fig, eixos = plt.subplots(2, 4, figsize=(10, 5.2), constrained_layout=True)
    for ax, (algo, titulo) in zip(eixos.flat, ALGORITMOS):
        estilo_eixo(ax)
        for est in ESTRUTURAS:
            pontos = sorted((r["v_mais_e"], r["tempo_ms"], r["tempo_desvio"])
                            for (a, e, _), r in resumo.items() if a == algo and e == est)
            if not pontos:
                continue
            xs, ys, ds = zip(*pontos)
            ax.errorbar(xs, ys, yerr=ds, color=COR[est], marker=MARCADOR[est], markersize=4,
                        linestyle=LINHA[est], linewidth=1.5, capsize=2, elinewidth=0.8,
                        label=est, zorder=3)
            # Só a referência O(V+E), ancorada no menor ponto da lista. A matriz de
            # bits custa V²/64 + E: nas amostras o termo V²/64 é desprezível, e só no
            # recorte ele passa a pesar. Uma reta V² ancorada no menor ponto
            # exageraria essa diferença; o desvio da matriz acima de O(V+E) já a mostra.
            if est == "lista":
                referencia(ax, xs, xs[0], ys[0], 1, "O(V+E)")
        ax.set_xscale("log")
        ax.set_yscale("log")
        ax.set_title(titulo, fontsize=8.5, color=TINTA, loc="left")
        ax.set_xlabel("|V| + |E|", fontsize=7, color=TINTA_2)
        ax.set_ylabel("tempo (ms)", fontsize=7, color=TINTA_2)

    legenda = eixos.flat[-1]
    legenda.axis("off")
    for est in ESTRUTURAS:
        legenda.plot([], [], color=COR[est], marker=MARCADOR[est], linestyle=LINHA[est],
                     linewidth=1.5, markersize=4, label=f"{est} de adjacência")
    legenda.plot([], [], color=REFERENCIA, linestyle=":", linewidth=0.9, label="referência O(V+E)")
    legenda.legend(loc="center", frameon=False, fontsize=7.5, labelcolor=TINTA)
    legenda.text(0.5, 0.08, "média ± desvio padrão\nexecução 1 (aquecimento) descartada",
                 ha="center", fontsize=6.5, color=TINTA_2, transform=legenda.transAxes)

    fig.savefig(os.path.join(FIGS, "tempo.png"), dpi=200, facecolor="white")
    plt.close(fig)


def figura_memoria(resumo):
    """Memória por tamanho, média entre os algoritmos: a estrutura domina a conta,
    e as estruturas auxiliares são as mesmas nas duas representações."""
    por_n = defaultdict(lambda: defaultdict(list))
    for (algo, est, n), r in resumo.items():
        por_n[n][est].append(r["memoria_kb"])
    ns = sorted(por_n)
    rotulos = [f"{n:,}".replace(",", ".") if n <= 1000 else f"recorte\n({n:,})".replace(",", ".")
               for n in ns]

    fig, ax = plt.subplots(figsize=(6.4, 3.6), constrained_layout=True)
    estilo_eixo(ax)
    largura = 0.38
    for i, est in enumerate(ESTRUTURAS):
        valores = [statistics.mean(por_n[n][est]) / 1024 for n in ns]
        posicoes = [k + (i - 0.5) * (largura + 0.02) for k in range(len(ns))]
        ax.bar(posicoes, valores, width=largura, color=COR[est], label=f"{est} de adjacência",
               zorder=3, edgecolor="white", linewidth=1)
    for k, n in enumerate(ns):
        lista = statistics.mean(por_n[n]["lista"])
        matriz = statistics.mean(por_n[n]["matriz"])
        ax.annotate(f"{matriz / lista:.1f}×".replace(".", ","), (k + 0.2, matriz / 1024), xytext=(0, 3),
                    textcoords="offset points", ha="center", fontsize=7, color=TINTA)
    ax.set_yscale("log")
    ax.set_xticks(range(len(ns)))
    ax.set_xticklabels(rotulos, fontsize=7)
    ax.set_xlabel("vértices da instância (N)", fontsize=7.5, color=TINTA_2)
    ax.set_ylabel("memória (MB, escala log)", fontsize=7.5, color=TINTA_2)
    ax.set_title("Memória: lista x matriz de adjacência", fontsize=9, color=TINTA, loc="left")
    ax.legend(frameon=False, fontsize=7.5, labelcolor=TINTA, loc="upper left")
    ax.text(1.0, -0.22, "média entre os algoritmos; acima das barras, quantas vezes a matriz usa mais",
            transform=ax.transAxes, ha="right", fontsize=6.5, color=TINTA_2)
    fig.savefig(os.path.join(FIGS, "memoria.png"), dpi=200, facecolor="white")
    plt.close(fig)


# ---------------------------------------------------------------- Fase II (#71)

ALGORITMOS_FASE2 = [
    ("dijkstra", "Dijkstra (grafo com peso)"),
    ("clique", "Clique Máxima exata"),
    ("clique-gulosa", "Clique Máxima gulosa"),
]
# Exata x gulosa: cores dos slots 3 e 4 da mesma paleta categórica.
COR_CLIQUE = {"clique": "#1f9e74", "clique-gulosa": "#9b59b6"}
ROTULO_CLIQUE = {"clique": "exata", "clique-gulosa": "gulosa"}


def rotulo_n(n):
    return f"{n:,}".replace(",", ".") if n <= 1000 else f"recorte\n({n:,})".replace(",", ".")


def referencia_dijkstra(ax, pontos):
    """O((V+E) log V), ancorada no menor ponto. `pontos` traz (|V|+|E|, N, tempo)."""
    x0, n0, y0 = pontos[0]
    xs = [p[0] for p in pontos]
    ys = [y0 * (x * math.log2(n)) / (x0 * math.log2(n0)) for x, n, _ in pontos]
    ax.plot(xs, ys, color=REFERENCIA, linewidth=0.9, linestyle=":", zorder=1)
    ax.annotate("O((V+E) log V)", (xs[-1], ys[-1]), xytext=(3, 0), textcoords="offset points",
                fontsize=6.5, color=TINTA_2, va="center")


def figura_tempo_fase2(resumo):
    fig, eixos = plt.subplots(1, 4, figsize=(10, 2.9), constrained_layout=True)
    for ax, (algo, titulo) in zip(eixos, ALGORITMOS_FASE2):
        estilo_eixo(ax)
        for est in ESTRUTURAS:
            pontos = sorted((r["v_mais_e"], n, r["tempo_ms"], r["tempo_desvio"])
                            for (a, e, n), r in resumo.items() if a == algo and e == est)
            if not pontos:
                continue
            xs, ns, ys, ds = zip(*pontos)
            ax.errorbar(xs, ys, yerr=ds, color=COR[est], marker=MARCADOR[est], markersize=4,
                        linestyle=LINHA[est], linewidth=1.5, capsize=2, elinewidth=0.8, zorder=3)
            if algo == "dijkstra" and est == "lista":
                referencia_dijkstra(ax, list(zip(xs, ns, ys)))
        ax.set_xscale("log")
        ax.set_yscale("log")
        ax.set_title(titulo, fontsize=8.5, color=TINTA, loc="left")
        ax.set_xlabel("|V| + |E| do grafo usado", fontsize=7, color=TINTA_2)
        ax.set_ylabel("tempo (ms)", fontsize=7, color=TINTA_2)

    legenda = eixos[-1]
    legenda.axis("off")
    for est in ESTRUTURAS:
        legenda.plot([], [], color=COR[est], marker=MARCADOR[est], linestyle=LINHA[est],
                     linewidth=1.5, markersize=4, label=f"{est} de adjacência")
    legenda.plot([], [], color=REFERENCIA, linestyle=":", linewidth=0.9,
                 label="referência O((V+E) log V)")
    legenda.legend(loc="center", frameon=False, fontsize=7.5, labelcolor=TINTA)
    legenda.text(0.5, 0.02, "média ± desvio padrão\nexecução 1 (aquecimento) descartada\n"
                 "Dijkstra: só o algoritmo, sem montar os pesos\nclique: visão recíproca",
                 ha="center", fontsize=6.5, color=TINTA_2, transform=legenda.transAxes)
    fig.savefig(os.path.join(FIGS, "tempo.png"), dpi=200, facecolor="white")
    plt.close(fig)


def ler_qualidade(caminho):
    """Linhas de qualidade_clique.csv da lista. Lista e matriz têm de dar a
    mesma clique (#12); se não derem, o gráfico não esconde: para com erro."""
    por_chave = defaultdict(dict)
    with open(caminho, newline="", encoding="utf-8") as f:
        for linha in csv.DictReader(f):
            por_chave[linha["dataset"]][linha["estrutura"]] = linha
    linhas = []
    for dataset, por_est in sorted(por_chave.items()):
        campos = ("exata_tam", "exata_terminou", "gulosa_tam")
        if "matriz" in por_est and "lista" in por_est and any(
                por_est["lista"][c] != por_est["matriz"][c] for c in campos):
            sys.exit(f"erro: lista e matriz deram cliques diferentes em {dataset}")
        linhas.append(por_est.get("lista") or por_est["matriz"])
    return linhas


def figura_clique(resumo, qualidade):
    fig, (ax_t, ax_q) = plt.subplots(1, 2, figsize=(8.4, 3.2), constrained_layout=True)

    estilo_eixo(ax_t)
    for algo in ("clique", "clique-gulosa"):
        pontos = sorted((n, r["tempo_ms"], r["tempo_desvio"])
                        for (a, e, n), r in resumo.items() if a == algo and e == "lista")
        if not pontos:
            continue
        ns, ys, ds = zip(*pontos)
        ax_t.errorbar(range(len(ns)), ys, yerr=ds, color=COR_CLIQUE[algo], marker="o", markersize=4,
                      linewidth=1.5, capsize=2, elinewidth=0.8, label=ROTULO_CLIQUE[algo], zorder=3)
        ax_t.set_xticks(range(len(ns)))
        ax_t.set_xticklabels([rotulo_n(n) for n in ns], fontsize=7)
    ax_t.set_yscale("log")
    ax_t.set_title("Tempo: exata x gulosa (lista)", fontsize=8.5, color=TINTA, loc="left")
    ax_t.set_xlabel("vértices da instância (N)", fontsize=7, color=TINTA_2)
    ax_t.set_ylabel("tempo (ms, média das 3 sementes)", fontsize=7, color=TINTA_2)
    ax_t.legend(frameon=False, fontsize=7.5, labelcolor=TINTA, loc="upper left")

    estilo_eixo(ax_q)
    ns = sorted({int(l["N"]) for l in qualidade})
    for k, n in enumerate(ns):
        do_n = [l for l in qualidade if int(l["N"]) == n]
        for j, l in enumerate(do_n):
            x = k + (j - (len(do_n) - 1) / 2) * 0.12
            razao = float(l["razao"])
            ax_q.scatter([x], [razao], color=COR_CLIQUE["clique-gulosa"] if razao < 1 else COR_CLIQUE["clique"],
                         s=22, zorder=3)
            if razao < 1:   # só os erros ganham rótulo; os acertos estão todos em 1,0
                ax_q.annotate(f"achou {l['gulosa_tam']} de {l['exata_tam']}", (x, razao), xytext=(0, -10),
                              textcoords="offset points", ha="center", fontsize=6.5, color=TINTA_2)
    ax_q.axhline(1.0, color=REFERENCIA, linewidth=0.8, linestyle=":", zorder=1)
    ax_q.set_xticks(range(len(ns)))
    ax_q.set_xticklabels([rotulo_n(n) for n in ns], fontsize=7)
    ax_q.set_ylim(0.85, 1.05)
    ax_q.text(0.02, 0.96, "em 1,0: a gulosa achou a clique máxima", transform=ax_q.transAxes,
              fontsize=6.5, color=TINTA_2, va="top")
    ax_q.set_title("Qualidade da gulosa: tamanho achado / máximo", fontsize=8.5, color=TINTA, loc="left")
    ax_q.set_xlabel("vértices da instância (N); um ponto por semente", fontsize=7, color=TINTA_2)
    ax_q.set_ylabel("gulosa / exata", fontsize=7, color=TINTA_2)
    fig.savefig(os.path.join(FIGS, "clique.png"), dpi=200, facecolor="white")
    plt.close(fig)


def figura_memoria_fase2(resumo):
    fig, eixos = plt.subplots(1, 2, figsize=(9, 3.3), constrained_layout=True)
    for ax, (algo, titulo) in zip(eixos, [("dijkstra", "Dijkstra: matriz com peso x lista"),
                                          ("clique", "Clique exata: visão recíproca, sem peso")]):
        estilo_eixo(ax)
        ns = sorted({n for (a, _, n) in resumo if a == algo})
        largura = 0.38
        for i, est in enumerate(ESTRUTURAS):
            valores = [resumo[(algo, est, n)]["memoria_kb"] / 1024 for n in ns]
            posicoes = [k + (i - 0.5) * (largura + 0.02) for k in range(len(ns))]
            ax.bar(posicoes, valores, width=largura, color=COR[est], label=f"{est} de adjacência",
                   zorder=3, edgecolor="white", linewidth=1)
        for k, n in enumerate(ns):
            lista = resumo[(algo, "lista", n)]["memoria_kb"]
            matriz = resumo[(algo, "matriz", n)]["memoria_kb"]
            ax.annotate(f"{matriz / lista:.1f}×".replace(".", ","), (k + 0.2, matriz / 1024), xytext=(0, 3),
                        textcoords="offset points", ha="center", fontsize=7, color=TINTA)
        ax.set_yscale("log")
        ax.set_xticks(range(len(ns)))
        ax.set_xticklabels([rotulo_n(n) for n in ns], fontsize=7)
        ax.set_xlabel("vértices da instância (N)", fontsize=7.5, color=TINTA_2)
        ax.set_ylabel("memória (MB, escala log)", fontsize=7.5, color=TINTA_2)
        ax.set_title(titulo, fontsize=9, color=TINTA, loc="left")
        ax.legend(frameon=False, fontsize=7, labelcolor=TINTA, loc="upper left")
    eixos[-1].text(1.0, -0.24, "média das 3 sementes; acima das barras, quantas vezes a matriz usa o que a lista usa",
                   transform=eixos[-1].transAxes, ha="right", fontsize=6.5, color=TINTA_2)
    fig.savefig(os.path.join(FIGS, "memoria.png"), dpi=200, facecolor="white")
    plt.close(fig)


def main():
    if not os.path.exists(LOG):
        sys.exit(f"erro: {LOG} não existe; rode antes scripts/bateria.py" + (" --fase 2" if FASE == 2 else ""))
    os.makedirs(FIGS, exist_ok=True)
    resumo = resumir(ler_medicoes(LOG))
    if not resumo:
        sys.exit(f"erro: {LOG} não tem medições além do aquecimento")
    gravar_resumo(resumo)
    figs = os.path.relpath(FIGS, RAIZ)
    if FASE == 1:
        figura_tempo(resumo)
        figura_memoria(resumo)
        print(f"gravados {os.path.relpath(RESUMO, RAIZ)}, {figs}/tempo.png e {figs}/memoria.png")
        return
    if not os.path.exists(QUALIDADE):
        sys.exit(f"erro: {QUALIDADE} não existe; rode antes scripts/bateria.py --fase 2")
    figura_tempo_fase2(resumo)
    figura_clique(resumo, ler_qualidade(QUALIDADE))
    figura_memoria_fase2(resumo)
    print(f"gravados {os.path.relpath(RESUMO, RAIZ)}, {figs}/tempo.png, {figs}/clique.png e {figs}/memoria.png")


if __name__ == "__main__":
    main()
