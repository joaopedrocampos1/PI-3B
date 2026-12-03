#!/usr/bin/env python3
"""Bateria de testes de estresse (#27), seguindo o protocolo da Metodologia do
artigo (#26):

  13 instâncias (as 12 amostras de data/samples e o recorte de 10 mil
  vértices, data/recorte_n10000.txt, que substitui o grafo completo: #59)
  x 2 representações (lista e matriz)
  x 6 algoritmos (bfs, dfs, componentes, ciclos, bipartido, articulacao),
  cada configuração executada 11 vezes seguidas; a 1ª é o aquecimento.

BFS e DFS partem da semente da própria instância, lida do cabeçalho do
arquivo ("# semente: ..."); o recorte é tratado como as amostras, o que dá
156 configurações. Cada execução acrescenta uma linha a results/log.csv
(componentes acrescenta duas: fortes e fracos). Uma configuração que falha,
como a matriz sem memória, é registrada em results/inviaveis.csv e a bateria
segue: o protocolo trata esse limite como resultado.

Uso, a partir de qualquer pasta:
  python3 scripts/bateria.py

Para um teste rápido, sem seguir o protocolo inteiro, as mesmas variáveis de
ambiente do antigo bateria.sh (INSTANCIAS separadas por espaço):
  REPETICOES=2 LOG=bin/log.csv INVIAVEIS=bin/inviaveis.csv \\
  INSTANCIAS="data/samples/bfs_9487272_n100.txt" python3 scripts/bateria.py
No PowerShell, defina antes com $env:REPETICOES = "2" etc.

Fase II (#71): com --fase 2, a mesma bateria roda dijkstra, clique (exata, com
o limite de tempo padrão da CLI) e clique-gulosa, nas mesmas 13 instâncias e
nas duas representações: 78 configurações. Tudo vai para results/fase2/, sem
tocar nos arquivos da Fase I. O Dijkstra parte da semente da instância, como a
BFS. A clique exata que estoura o limite de tempo (código de saída 3) não é
falha: a configuração vai para results/fase2/limite_tempo.csv, e não para
inviaveis.csv. O tamanho das cliques, para a qualidade da heurística, vai para
results/fase2/qualidade_clique.csv. LIMITE_MS troca o limite da clique exata
(em ms), por exemplo para testar esse caminho com um limite minúsculo.
  python3 scripts/bateria.py --fase 2
"""

import glob
import os
import re
import subprocess
import sys
import time

from comum import GRAFOS, compilar, ir_para_raiz
from maquina import descrever_maquina

RECORTE = "data/recorte_n10000.txt"
ESTRUTURAS = ["lista", "matriz"]


def ler_fase(argv):
    """--fase 1 (padrão) ou --fase 2, também na forma --fase=2."""
    fase = "1"
    for i, arg in enumerate(argv):
        if arg == "--fase" and i + 1 < len(argv):
            fase = argv[i + 1]
        elif arg.startswith("--fase="):
            fase = arg.split("=", 1)[1]
    if fase not in ("1", "2"):
        sys.exit(f"erro: --fase aceita 1 ou 2, não '{fase}'")
    return int(fase)


FASE = ler_fase(sys.argv[1:])

# Por fase: algoritmos, os que partem de uma origem e a pasta dos resultados.
# A Fase II grava à parte para não alterar a bateria versionada da Fase I (#62).
if FASE == 1:
    ALGORITMOS = ["bfs", "dfs", "componentes", "ciclos", "bipartido", "articulacao"]
    COM_ORIGEM = ("bfs", "dfs")
    PASTA = "results"
else:
    ALGORITMOS = ["dijkstra", "clique", "clique-gulosa"]
    COM_ORIGEM = ("dijkstra",)
    PASTA = os.path.join("results", "fase2")

# Código de saída da clique exata que parou no limite de tempo (src/main.c).
CODIGO_LIMITE_DE_TEMPO = 3
CLIQUES = ("clique", "clique-gulosa")

REPETICOES = int(os.environ.get("REPETICOES", "11"))
LOG = os.environ.get("LOG", os.path.join(PASTA, "log.csv"))
INVIAVEIS = os.environ.get("INVIAVEIS", os.path.join(PASTA, "inviaveis.csv"))
MAQUINA = os.environ.get("MAQUINA", os.path.join(PASTA, "maquina.txt"))
LIMITE_TEMPO = os.environ.get("LIMITE_TEMPO", os.path.join(PASTA, "limite_tempo.csv"))
QUALIDADE = os.environ.get("QUALIDADE", os.path.join(PASTA, "qualidade_clique.csv"))
ERROS = os.path.join("bin", "bateria_erros.txt")


def instancias():
    if os.environ.get("INSTANCIAS"):
        return os.environ["INSTANCIAS"].split()
    return sorted(glob.glob("data/samples/bfs_*.txt")) + [RECORTE]


def origens_de(instancia):
    """A semente de uma instância está no cabeçalho gravado por --amostrar
    e --recorte ("# semente: <id>"); nas amostras, também no nome,
    bfs_<semente>_n<N>.txt. Sem nenhum dos dois, a bateria para: BFS e DFS
    não teriam de onde partir."""
    with open(instancia, encoding="utf-8", errors="replace") as f:
        for linha in f:
            if not linha.startswith("#"):
                break
            m = re.match(r"#\s*semente:\s*(\d+)", linha)
            if m:
                return [m.group(1)]
    m = re.match(r"bfs_(\d+)_n", os.path.basename(instancia))
    if not m:
        sys.exit(f"erro: {instancia} não informa a semente (cabeçalho \"# semente: <id>\")")
    return [m.group(1)]


def configuracoes(lista):
    """Uma tupla por configuração: (instância, estrutura, algoritmo, origem)."""
    for inst in lista:
        for est in ESTRUTURAS:
            for algo in ALGORITMOS:
                if algo in COM_ORIGEM:
                    for o in origens_de(inst):
                        yield inst, est, algo, o
                else:
                    yield inst, est, algo, "-"


def ler_clique(saida):
    """Tamanho, nós visitados e se a busca terminou, da saída de --algo clique
    e clique-gulosa (src/main.c, executar_clique)."""
    tam = re.search(r"tamanho: (\d+) vértices", saida)
    nos = re.search(r"nós visitados: (\d+)", saida)
    if not tam or not nos:
        return None
    return int(tam.group(1)), int(nos.group(1)), "máxima (a busca terminou)" in saida


def gravar_qualidade(cliques):
    """Uma linha por instância e estrutura: a clique exata, a gulosa e a razão
    entre os tamanhos (1 quando a heurística acertou)."""
    with open(QUALIDADE, "w", encoding="utf-8", newline="\n") as f:
        f.write("dataset,N,estrutura,exata_tam,exata_terminou,exata_nos,gulosa_tam,gulosa_nos,razao\n")
        pares = {(i, e) for (i, e, _) in cliques}
        for (inst, est) in sorted(pares, key=lambda p: (int(numero_de_vertices(p[0]) or 0), p)):
            exata = cliques.get((inst, est, "clique"))
            gulosa = cliques.get((inst, est, "clique-gulosa"))
            if not exata or not gulosa:
                continue
            razao = f"{gulosa[0] / exata[0]:.4f}" if exata[0] else ""
            f.write(f"{inst},{numero_de_vertices(inst)},{est},{exata[0]},{'sim' if exata[2] else 'nao'},"
                    f"{exata[1]},{gulosa[0]},{gulosa[1]},{razao}\n")


def numero_de_vertices(instancia):
    """N do cabeçalho ("# N: <n>"), gravado por --amostrar e --recorte."""
    with open(instancia, encoding="utf-8", errors="replace") as f:
        for linha in f:
            if not linha.startswith("#"):
                break
            m = re.match(r"#\s*N:\s*(\d+)", linha)
            if m:
                return m.group(1)
    return ""


def main():
    ir_para_raiz()
    lista = instancias()

    if os.path.isfile(LOG) and os.path.getsize(LOG) > 0:
        sys.exit(f"erro: {LOG} já existe. A bateria grava um log limpo; mova ou apague o atual antes.")
    for f in lista:
        if not os.path.isfile(f):
            sys.exit(f"erro: {f} não existe")
    compilar()
    os.makedirs(PASTA, exist_ok=True)

    # Especificação da máquina, exigida pelo protocolo.
    with open(MAQUINA, "w", encoding="utf-8", newline="\n") as f:
        f.write(descrever_maquina(REPETICOES))

    if not (os.path.isfile(INVIAVEIS) and os.path.getsize(INVIAVEIS) > 0):
        with open(INVIAVEIS, "w", encoding="utf-8", newline="\n") as f:
            f.write("dataset,estrutura,algoritmo,origem,codigo\n")
    if FASE == 2 and not (os.path.isfile(LIMITE_TEMPO) and os.path.getsize(LIMITE_TEMPO) > 0):
        with open(LIMITE_TEMPO, "w", encoding="utf-8", newline="\n") as f:
            f.write("dataset,estrutura,algoritmo,execucao\n")
    cliques = {}   # (instância, estrutura, algoritmo) -> (tamanho, nós, terminou)

    confs = list(configuracoes(lista))
    total = len(confs)
    inicio = time.monotonic()
    print(f"bateria da Fase {FASE}: {total} configurações x {REPETICOES} execuções, log em {LOG}",
          flush=True)

    with open(ERROS, "a", encoding="utf-8") as erros:
        for feitas, (inst, est, algo, origem) in enumerate(confs, 1):
            args = [GRAFOS, "--input", inst, "--struct", est, "--algo", algo, "--log", LOG]
            if origem != "-":
                args += ["--source", origem]
            if algo == "clique" and os.environ.get("LIMITE_MS"):
                args += ["--limite", os.environ["LIMITE_MS"]]   # padrão: o da CLI

            for execucao in range(1, REPETICOES + 1):
                # a saída só interessa para o tamanho das cliques, lido na 1ª execução
                ler = algo in CLIQUES and execucao == 1
                proc = subprocess.run(args + ["--execucao", str(execucao)],
                                      stdout=subprocess.PIPE if ler else subprocess.DEVNULL,
                                      stderr=erros, text=ler)
                codigo = proc.returncode
                if ler and codigo in (0, CODIGO_LIMITE_DE_TEMPO):
                    lido = ler_clique(proc.stdout)
                    if lido:
                        cliques[(inst, est, algo)] = lido
                if codigo == CODIGO_LIMITE_DE_TEMPO and algo == "clique":
                    # não é falha: a linha do log foi gravada, mas a resposta
                    # não é garantidamente a máxima. As outras execuções
                    # levariam o limite inteiro cada uma, então a configuração para.
                    with open(LIMITE_TEMPO, "a", encoding="utf-8", newline="\n") as f:
                        f.write(f"{inst},{est},{algo},{execucao}\n")
                    print(f"  limite de tempo: {inst} {est} {algo}")
                    break
                if codigo != 0:
                    with open(INVIAVEIS, "a", encoding="utf-8", newline="\n") as f:
                        f.write(f"{inst},{est},{algo},{origem},{codigo}\n")
                    print(f"  inviável: {inst} {est} {algo} (código {codigo})")
                    break

            decorrido = int(time.monotonic() - inicio)
            nome = os.path.basename(inst)
            print(f"[{feitas:3d}/{total}] {nome:<42} {est:<6} {algo:<12} {decorrido:5d}s", flush=True)

    if FASE == 2:
        gravar_qualidade(cliques)
    with open(LOG, encoding="utf-8") as f:
        linhas = sum(1 for _ in f) - 1
    print(f"bateria concluída em {int(time.monotonic() - inicio)} s: {linhas} linhas em {LOG}")


if __name__ == "__main__":
    main()
