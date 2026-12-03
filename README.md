# PI-3B — Análise de Redes Sociais e Disseminação de Informação

Projeto Integrador da disciplina de **Teoria dos Grafos** — estudo de caso 9.

Modelagem de uma rede social real como grafo para investigar **como a informação se
espalha**: quão distantes os usuários estão entre si, que parcelas da rede ficam
inalcançáveis a partir de um ponto, e quais usuários funcionam como pontes cuja
remoção fragmenta a rede.

> **Status:** Fase I em desenvolvimento. O programa lê o dataset, gera as amostras do
> protocolo experimental, monta o grafo como lista ou matriz e executa os seis algoritmos
> da Fase I (BFS, DFS, componentes conexos, ciclos, bipartição, pontes e articulação),
> além dos graus de separação, registrando tempo e memória de cada execução.
> O andamento fica no [board do projeto](https://github.com/users/joaopedrocampos1/projects/4)
> e nas [issues](https://github.com/joaopedrocampos1/PI-3B/issues).

## Modelagem

| Elemento | Representa |
|---|---|
| Vértice | Um usuário do Twitter |
| Aresta A → B | O usuário A segue o usuário B |

O grafo é **direcionado**, e a Fase I o trata como **não valorado**: nenhuma aresta tem
peso, e o interesse é puramente topológico. Pesos entram só na Fase II.

Como nem todo algoritmo é definido para grafos direcionados, a mesma base é lida de
três formas:

| Visão | Usada em |
|---|---|
| Direcionada | BFS e graus de separação, detecção de ciclos |
| Simetrizada (A → B vira A — B) | bipartição, pontes e vértices de articulação |
| Recíproca (só pares que se seguem mutuamente) | Clique Máxima, na Fase II |

## Perguntas que a Fase I pretende responder

- Qual a distância média entre dois usuários, e quantos saltos são necessários para
  alcançar toda a rede a partir de um único ponto de partida?
- A rede é conexa? Qual o tamanho do componente gigante e quanto público fica fora
  do alcance de uma campanha que comece dentro dele?
- Existem ciclos de propagação, em que a informação retorna à origem?
- O grafo é bipartido — ou seja, dá para separar os usuários em dois grupos sem
  relação interna?
- Quais são os usuários-ponte e os canais críticos, cuja remoção isola grupos
  inteiros?

## Requisitos

| ID | Requisito |
|---|---|
| RF01 | Carregar grafos de datasets reais com no mínimo 1.000 vértices |
| RF02 | Alternar entre Lista e Matriz de Adjacência para comparar consumo de memória |
| RF03 | Registrar tempo de execução (ms) e consumo de memória de cada algoritmo |
| RNF01 | Implementação autoral em C, sem bibliotecas prontas de grafos nos algoritmos core |

Scripts auxiliares de geração de gráficos podem usar Python ou gnuplot — a restrição
do RNF01 vale para os algoritmos de grafos, não para o ferramental de análise.

## Algoritmos da Fase I

| Algoritmo | Pergunta que responde |
|---|---|
| BFS | Graus de separação, distância média, excentricidade |
| DFS iterativa | Base para ciclos e classificação de arestas |
| Componentes conexos (Tarjan) | Fortemente conexos: quem alcança quem e o público inalcançável; fracamente conexos: se a rede é uma peça só |
| Detecção de ciclos | Caminhos de retorno da informação |
| Verificação de bipartição | Separabilidade em dois grupos |
| Tarjan | Pontes e vértices de articulação |

A DFS é implementada com **pilha explícita**, não por recursão: com dezenas de
milhares de vértices a versão recursiva estoura a pilha de chamadas.

## Estrutura do repositório

```
├── include/
├── src/
├── data/
│   ├── raw/
│   ├── samples/
│   └── recorte_n10000.txt
├── results/
│   ├── log.csv
│   ├── dot/
│   └── figs/
├── scripts/
├── tests/
├── docs/
└── bin/
```

Em uma frase: `data/` é o que entra, `src/` e `include/` são o que você escreve,
`results/` é o que sai, e `scripts/`, `tests/` e `docs/` são o apoio para analisar,
validar e escrever.

**`include/`** — os headers (`.h`). O principal é o `graph.h`, que declara a interface
do grafo (criar, inserir aresta, vizinhos, grau) sem dizer se por baixo é lista ou
matriz. É isso que permite trocar a estrutura em tempo de execução (RF02), e é o que os
algoritmos enxergam.

**`src/`** — todo o código C: parser, as duas representações, os seis algoritmos,
instrumentação e o `main.c`.

**`data/raw/`** — o dataset original, **nunca editado** e não versionado (veja
[Dataset](#dataset)). É opcional: só serve para regerar o recorte e as amostras.

**`data/recorte_n10000.txt`** — o recorte de 10 mil vértices que faz o papel do grafo
completo no protocolo (#59). Versionado, então todos os comandos deste README rodam sem
baixar nada.

**`data/samples/`** — os subgrafos de N = 100, 250, 500 e 1.000 gerados a partir do raw,
um arquivo por semente e tamanho (`bfs_<semente>_n<N>.txt`). Ficam separados porque são
derivados: podem ser apagados e regerados com `--amostrar`, que produz exatamente os
mesmos arquivos. São versionados para que todos rodem os experimentos sobre as mesmas
amostras.

**`results/log.csv`** — uma linha por execução de algoritmo da bateria, com tempo em
milissegundos e consumo de memória (RF03). É a matéria-prima dos gráficos e a evidência
experimental do artigo, por isso é versionado. Só a bateria escreve nele: o uso normal
do programa grava em `results/execucoes.csv`, e os exemplos deste README gravam em
`results/exemplos/`, os dois fora do git.

**`results/dot/`** — os grafos exportados em formato Graphviz, para visualização.

**`results/figs/`** — as imagens: os `.dot` renderizados e os gráficos de desempenho.
É de onde as figuras saem para dentro do artigo.

**`scripts/`** — Python para baixar o dataset, rodar a bateria, ler o `log.csv` e
desenhar os gráficos, mais a renderização dos `.dot` em lote. Fica separado de propósito: o RNF01 proíbe biblioteca
pronta de grafos nos algoritmos, mas não no ferramental de análise, e essa fronteira
precisa ser visível.

**`tests/`** — os grafos de resultado conhecido (linha, ciclo, estrela, desconexo,
bipartido). São pequenos e a resposta certa é sabida de antemão, então servem para
provar que o algoritmo está correto antes de soltá-lo sobre 1.000 vértices.

**`docs/`** — o artigo no template SBC: o fonte em `docs/artigo/artigo.tex` e o PDF
compilado ao lado. Para recompilar, `latexmk -pdf artigo.tex` dentro de `docs/artigo/`.

**`bin/`** — o executável compilado. Está no `.gitignore`: binário não se versiona, cada
um gera o seu.

### Organização de `src/`

`src/` e `include/` são planos — o nome do arquivo já diz a que módulo ele pertence,
sem subpastas espelhadas.

| Prefixo | Módulo | Responsável |
|---|---|---|
| `edgelist.c` `idmap.c` | leitura da edge list e remapeamento de IDs | DEV1 |
| `subgraph.c` | amostragem para o protocolo experimental | DEV1 |
| `graph.c` `graph_list.c` `graph_matrix.c` | as duas representações e o despacho entre elas | DEV2 |
| `bfs.c` `separacao.c` `componentes.c` `bipartido.c` | buscas em largura, graus de separação, conectividade e bipartição | DEV3 |
| `dfs.c` `cycles.c` `tarjan.c` | busca em profundidade e algoritmos estruturais | DEV4 |
| `timer.c` `memtrack.c` `logger.c` | instrumentação de tempo, memória e log | DEV4 |
| `cli.c` `main.c` `dot.c` | linha de comando, ligação dos módulos e exportação Graphviz | — |

A separação por arquivo importa mais do que parece: com cinco pessoas commitando em
paralelo por quatro semanas, cada um mexendo nos seus arquivos reduz conflito de merge.
O `graph.h` é a única fronteira realmente compartilhada — por isso mudanças nele exigem
revisão de mais de uma pessoa.

## Visualização

Com `--dot <arquivo>`, o programa grava o grafo em formato Graphviz, com o resultado do
`--algo` destacado. Os desenhos versionados estão em `results/dot/`: os seis algoritmos
sobre os dois grafos da conferência manual e sobre uma amostra de 100 vértices, cada
`.dot` acompanhado do seu PNG.

```bash
./bin/grafos --input tests/grafos/conferencia_g1.txt --algo articulacao --dot results/exemplos/g1.dot
dot -Tpng results/exemplos/g1.dot -o results/exemplos/g1.png    # requer o Graphviz

python3 scripts/gerar_desenhos.py   # refaz todos os desenhos de results/dot/
python3 scripts/render_dot.py       # só renderiza os .dot que já existem
```

| `--algo` | O que o desenho destaca |
|---|---|
| `bfs` | origem com borda vermelha, alcançados em azul, árvore do BFS em vermelho |
| `dfs` | origem com borda vermelha, árvore da origem em azul |
| `componentes` | os sete maiores componentes fortemente conexos, um em cada cor; os demais em cinza; os unitários sem cor |
| `ciclos` | o ciclo de exemplo em vermelho |
| `bipartido` | os dois lados em azul e laranja; se não for bipartido, o ciclo ímpar em vermelho |
| `articulacao` | vértices de articulação com borda vermelha, pontes em vermelho |
| `dijkstra` | origem com borda vermelha, alcançados em azul; com `--target`, o caminho de menor atrito em vermelho; sem ele, a árvore de caminhos mínimos em vermelho |
| `clique`, `clique-gulosa` | a clique encontrada em laranja, com borda e arestas em vermelho |
| sem `--algo` | só o grafo, na visão direcionada |

O desenho usa a visão do grafo do algoritmo: `digraph` na direcionada, `graph` (cada
aresta uma vez) nas sem sentido. Ele é gravado depois da medição, então não entra no
tempo nem na memória do log.

A visualização só é legível em grafos pequenos: com mais de algumas centenas de
vértices o resultado vira uma mancha. Acima de 30 vértices, o próprio `.dot` pede o
layout `sfdp`, por forças, no lugar do layout em camadas, que numa rede densa fica
ilegível e leva dezenas de segundos para sair.

## Do zero à primeira execução

### Pré-requisitos

- **Sistema:** Linux, macOS ou Windows (nativo com MinGW-w64, ou pelo WSL). A
  medição de tempo e memória tem uma versão POSIX e uma versão Windows
  (`src/timer.c`, `src/memtrack.c`); veja [No Windows](#no-windows-mingw-w64) abaixo.
- **Compilação:** `gcc` com suporte a C11 e `make` (no Windows, `mingw32-make`).
- **Scripts** (`scripts/` e `tests/run_tests.py`): Python 3, só com a biblioteca
  padrão. Rodam igual no Linux, no macOS e no Windows. As 12 amostras e o recorte do
  protocolo já vêm no repositório; o ego-Twitter inteiro, opcional, só serve para
  regerá-los e vem de `scripts/baixar_dataset.py`.
- **Opcional:** `valgrind`, para conferir vazamentos.
- **Gráficos** (opcional, só para `scripts/graficos.py`): Python 3 com `matplotlib`.
- **Desenhos** (opcional, só para renderizar os `.dot`): Graphviz.

No Ubuntu/Debian (inclusive no WSL), tudo isso se instala com:

```bash
sudo apt install build-essential python3 valgrind python3-matplotlib graphviz
```

### No Windows (MinGW-w64)

Instale o gcc do MinGW-w64 (por exemplo, `winget install BrechtSanders.WinLibs.POSIX.UCRT`,
que traz o `gcc` e o `mingw32-make`) e rode, no PowerShell, no cmd ou no Git Bash:

```powershell
mingw32-make                  # compila bin\grafos.exe
mingw32-make test             # roda os testes; deve terminar com "0 falha(s)" em todos
.\bin\grafos.exe --input data/samples/bfs_307642294_n1000.txt --algo componentes
```

O Makefile percebe sozinho se está no cmd/PowerShell ou num shell POSIX e ajusta os
comandos (`mkdir`, `del`/`rm`, `.exe`, `-lpsapi`). Testado com o gcc 16.1 (WinLibs, UCRT)
no Windows 11. Os scripts de `scripts/` são em Python e rodam direto no PowerShell ou no
cmd (`python scripts\bateria.py`, por exemplo); os desenhos precisam do Graphviz no PATH.

### Passo a passo

```bash
git clone https://github.com/joaopedrocampos1/PI-3B.git
cd PI-3B

make                          # compila bin/grafos
make test                     # roda os testes; deve terminar com "0 falha(s)" em todos

# primeira execução, sobre uma amostra versionada (não precisa do dataset)
./bin/grafos --input data/samples/bfs_307642294_n1000.txt --algo componentes

# o recorte de 10 mil vértices, que faz o papel do grafo completo (também versionado)
./bin/grafos --input data/recorte_n10000.txt
```

A execução de `componentes` imprime algo como:

```
data/samples/bfs_307642294_n1000.txt: 1000 vértices, 38064 arestas
Componentes fortemente conexos (lista, visão direcionada)
  componentes: ...
  tempo: ... ms | memória: ... KB (execução 1)
...
```

e acrescenta duas linhas a `results/execucoes.csv`, que fica fora do git.

## Compilação

Requer `gcc` e `make`. Nenhuma dependência externa.

```bash
make          # compila bin/grafos
make test     # compila e roda os testes de tests/ (ou: python3 tests/run_tests.py)
make clean
```

A compilação usa `-std=c11 -Wall -Wextra -pedantic -Werror`: qualquer aviso interrompe o
build. O código também deve rodar sem vazamentos sob `valgrind`.

Os testes usam só arquivos versionados (o recorte e os grafos de `tests/grafos/`): rodam
sem baixar nada, e nenhum é pulado.

## Uso

```bash
# lê o arquivo e mostra um resumo (vértices, arestas, linhas descartadas)
./bin/grafos --input data/recorte_n10000.txt

# com o dataset inteiro baixado (veja Dataset): regera as 12 amostras do protocolo
# e o recorte, idênticos aos versionados
./bin/grafos --input data/raw/twitter_combined.txt --amostrar data/samples
./bin/grafos --input data/raw/twitter_combined.txt --recorte 10000 --source 307642294 \
             --output data/recorte_n10000.txt
```

| Opção | Descrição |
|---|---|
| `--input` | Arquivo de entrada (edge list em CSV ou TXT). Obrigatória |
| `--struct` | `lista` ou `matriz`, alternável sem recompilar (RF02). Padrão: `lista` |
| `--algo` | `bfs`, `dfs`, `componentes`, `ciclos`, `bipartido`, `articulacao`, `separacao`, `dijkstra`, `clique`, `clique-gulosa` |
| `--source` | Vértice de origem (ID original), para os algoritmos que precisam de um. No `dijkstra`, quem publica a campanha |
| `--target` | Destino do `dijkstra` (ID original): mostra o caminho de menor atrito até ele. Opcional |
| `--limite` | Tempo máximo da `clique` exata, em ms; `0` desliga. Padrão: `60000` |
| `--output` | Arquivo de saída dos resultados |
| `--amostrar` | Pasta onde gravar as amostras: 3 sementes sorteadas × N = 100, 250, 500 e 1.000 |
| `--recorte` | Grava em `--output` o subgrafo dos N primeiros vértices de um BFS sem sentido a partir de `--source` |
| `--semente-rng` | Semente do sorteio das amostras. Padrão: `2026`, que gera os arquivos versionados |
| `--execucao` | Número desta execução, gravado no log. A 1 é o aquecimento. Padrão: `1` |
| `--log` | CSV onde cada execução de `--algo` acrescenta uma linha. Padrão: `results/execucoes.csv`, fora do git; a bateria usa `--log results/log.csv` |
| `--dot` | Grava o grafo em formato Graphviz, com o resultado de `--algo` destacado (veja [Visualização](#visualização)) |
| `--help` | Mostra a ajuda |

Toda opção aceita também a forma `--opcao=valor`.

Código de saída: `0` em caso de sucesso, `1` em erro (argumento inválido, arquivo
ilegível, vértice de origem inexistente), `2` quando o pedido não pôde ser atendido
por completo — uma amostra maior que o componente da semente — e `3` quando a `clique`
exata parou no `--limite` de tempo: a clique mostrada é válida, mas não garantidamente
a máxima. A linha do log é gravada do mesmo jeito, e a bateria registra a configuração
em `results/inviaveis.csv`, o que mede até onde a solução exata é viável.

```bash
# BFS a partir do usuário 307642294: alcance, excentricidade, distância média e
# histograma de distâncias (gravado em CSV com --output)
./bin/grafos --input data/samples/bfs_307642294_n1000.txt --algo bfs --source 307642294 \
             --struct matriz --output results/exemplos/bfs_hist.csv
```

```bash
# graus de separação entre perfis comuns e influenciadores (1% com mais seguidores),
# a partir de 1.000 perfis sorteados; grava results/exemplos/separacao_histograma.csv e
# results/exemplos/separacao_perfis.csv. Método e resultados versionados em
# results/separacao.md
./bin/grafos --input data/recorte_n10000.txt --algo separacao --output results/exemplos/separacao
```

```bash
# pontes e vértices de articulação, com o ranking por impacto de fragmentação: quantos
# usuários perdem contato com o maior pedaço da rede sem cada articulação
./bin/grafos --input data/recorte_n10000.txt --algo articulacao --output results/exemplos/articulacao.csv
```

Cada algoritmo roda sobre a visão do grafo definida para ele:

| `--algo` | Visão | Origem | O que mostra |
|---|---|---|---|
| `bfs` | direcionada | `--source` (obrigatória) | alcance, excentricidade, distância média, histograma |
| `dfs` | direcionada | `--source` (ou o primeiro vértice) | floresta da DFS: árvores e alcance da origem |
| `componentes` | direcionada e simetrizada | — | componentes fortemente e fracamente conexos |
| `ciclos` | direcionada | — | se há ciclo, um exemplo e a classificação das arestas |
| `bipartido` | simetrizada | — | se é bipartido; se não, um ciclo ímpar |
| `articulacao` | simetrizada | — | pontes e vértices de articulação, por impacto |
| `separacao` | direcionada | — | graus de separação entre perfis comuns e influenciadores |
| `dijkstra` | com peso, no sentido da propagação | `--source` (obrigatória) | atrito acumulado até cada vértice; com `--target`, o caminho de menor atrito |
| `clique` | recíproca | — | a Clique Máxima exata (câmaras de eco), com limite de tempo |
| `clique-gulosa` | recíproca | — | uma clique grande pela heurística gulosa, sem garantia de ser a máxima |

**Fase II.** O `dijkstra` roda sobre o grafo com peso do modelo de custo
([docs/modelo-custo.md](docs/modelo-custo.md)): cada "A segue B" vira a aresta B -> A,
no sentido em que a publicação anda, com peso `1 / (1 + contatos em comum)`. A partir
de quem publica (`--source`), a distância de cada vértice é o atrito acumulado até a
campanha chegar a ele. O tempo do log é só o do Dijkstra (o de montar o grafo com peso
aparece à parte na saída), e a memória inclui o grafo com peso. A `clique` e a
`clique-gulosa` rodam na visão recíproca, só com os pares que se seguem mutuamente.

```bash
# caminho de menor atrito para uma campanha de 307642294 chegar a 394653242
./bin/grafos --input data/recorte_n10000.txt --algo dijkstra --source 307642294 \
             --target 394653242 --output results/exemplos/dijkstra.csv

# a maior câmara de eco perfeita: exata (até 1 minuto) e pela heurística gulosa
./bin/grafos --input data/recorte_n10000.txt --algo clique --limite 60000
./bin/grafos --input data/recorte_n10000.txt --algo clique-gulosa --struct matriz
```

Formatos do `--output`: no `dijkstra`, um CSV `vertice,atrito,anterior` com os vértices
alcançados, o atrito acumulado e o vértice anterior no caminho de menor atrito (vazio
na origem); na `clique` e na `clique-gulosa`, um CSV `vertice` com os IDs da clique.

Os algoritmos estruturais (DFS, ciclos, bipartição e articulação) percorrem o grafo
inteiro, sem parar no primeiro resultado, para que o custo seja O(V + E) em qualquer
instância, como o protocolo experimental mede.

Toda execução de `--algo` acrescenta uma linha ao log (RF03), com as colunas
`timestamp, dataset, N, M, estrutura, algoritmo, tempo_ms, memoria_kb, execucao_num`.
O log padrão é `results/execucoes.csv`, fora do git; `--log` escolhe outro arquivo. Seguindo o protocolo do artigo, o tempo cobre só o algoritmo, e a
memória é o pico do memtrack entre o início da construção do grafo e o fim do
algoritmo. Como cada execução é um processo separado, o número da execução vem de
`--execucao`:

```bash
# 11 execuções da mesma configuração; a 1ª é o aquecimento, descartado na análise
for e in $(seq 1 11); do
    ./bin/grafos --input data/samples/bfs_307642294_n1000.txt --algo bfs \
                 --source 307642294 --struct lista --execucao $e
done
```

## Formato de entrada

Edge list, uma aresta por linha:

```
# linhas iniciadas por # são comentários
0 1
0 2
1 2
```

O leitor aceita separadores variados, ignora comentários e arestas duplicadas, e
reporta linhas malformadas. Como IDs de datasets reais costumam ser esparsos, eles são
remapeados internamente para o intervalo `0..V-1`, preservando o mapa inverso para
exibição.

## Formatos de saída

Os resultados vão para a saída padrão. Erros e avisos vão para a saída de erro.

| Arquivo | Gerado por | Colunas |
|---|---|---|
| `results/execucoes.csv` (ou `--log`) | toda execução de `--algo` | `timestamp,dataset,N,M,estrutura,algoritmo,tempo_ms,memoria_kb,execucao_num` |
| `--output` | `bfs` | `distancia,vertices`: quantos vértices estão a cada distância da origem |
| `--output` | `componentes` | `tipo,tamanho,componentes`: `tipo` é `fortes` ou `fracos` |
| `--output` | `dfs` | `vertice,descoberta,finalizacao`: tempos de cada vértice, de 1 a 2V |
| `--output` | `ciclos` | `posicao,vertice`: o ciclo de exemplo, na ordem dos repasses |
| `--output` | `bipartido` | `vertice,cor`: a cor (0 ou 1) de cada vértice |
| `--output` | `articulacao` | `vertice,impacto,pedacos`: as articulações, da de maior impacto para a de menor |
| `<prefixo>_histograma.csv` | `separacao` com `--output <prefixo>` | `saltos,pares_rede,perfis_influenciador` |
| `<prefixo>_perfis.csv` | `separacao` com `--output <prefixo>` | `perfil,alcancados,excentricidade,dist_media,dist_influenciador_mais_proximo,influenciadores_alcancados,dist_media_influenciadores` |
| `--dot` | qualquer `--algo` (menos `separacao`), ou nenhum | grafo em formato Graphviz (`.dot`), com o resultado destacado |
| `<pasta>/bfs_<semente>_n<N>.txt` | `--amostrar <pasta>` | edge list no formato de entrada, com cabeçalho de comentários |

No log, o `timestamp` está em UTC (ISO 8601), e o `algoritmo` é o nome de `--algo`,
exceto em `componentes`, que grava `componentes_fortes` e `componentes_fracos`. A pasta
de saída precisa existir: o programa não cria pastas.

## Dataset

**ego-Twitter**, da coleção SNAP de Stanford:
<https://snap.stanford.edu/data/ego-Twitter.html>

Cada linha `A B` significa que o usuário A **segue** o usuário B. O grafo é, portanto,
**direcionado**.

### O recorte de 10 mil vértices (versionado)

O grafo inteiro é pesado demais para rodar em qualquer máquina (a matriz de bits passa de
800 MB). No protocolo, o papel de "grafo completo" fica com um recorte versionado em
`data/recorte_n10000.txt` (#59):

| Medida | Valor |
|---|---|
| Como foi gerado | os 10.000 primeiros vértices de um BFS sem sentido a partir de 307642294 (a primeira semente sorteada com `--semente-rng 2026`), com todas as arestas entre eles |
| Vértices | 10.000 |
| Arestas | 376.035 |
| Densidade | 0,38%, abaixo do limiar de 1% em que a matriz de bits passa a ocupar menos que a lista |
| Matriz de bits | 12,5 MB |

Vértices e arestas foram conferidos por uma implementação independente em Python, que
refaz o BFS sobre o arquivo original e compara as arestas uma a uma.

### O dataset inteiro (opcional)

Não é versionado (44 MB descompactado) e só é necessário para regerar o recorte e as
amostras. Para obtê-lo:

```bash
python3 scripts/baixar_dataset.py
```

O script baixa o arquivo para `data/raw/`, confere o SHA-256 e descompacta.

Números medidos no arquivo inteiro:

| Medida | Valor |
|---|---|
| Vértices | 81.306 |
| Arestas distintas | 1.768.135 |
| Linhas no arquivo | 2.420.766 (652.609 duplicadas e 22 laços) |
| Pares que se seguem mutuamente | 425.839 (48,2% das arestas são recíprocas) |
| Arestas na versão simetrizada | 1.342.296 |
| Maior número de seguidores | 3.383 |
| Usuários que não seguem ninguém | 11.211 |
| Maior ID original | 568.770.231 |

Três consequências para a implementação:

- **O arquivo repete arestas.** Ele é a união das redes pessoais de vários usuários, e
  a mesma relação aparece em mais de uma delas. O leitor precisa descartar duplicatas
  e laços, senão graus e contagens saem inflados.
- **Os IDs não servem como índice.** Vão até 568 milhões para apenas 81 mil vértices,
  por isso são remapeados para `0..V-1` por uma tabela hash.
- **A matriz de adjacência fica pesada no grafo inteiro.** São 81 mil × 81 mil células:
  cerca de 6,6 GB a 1 byte por célula, ou 830 MB a 1 bit. Por isso o protocolo usa o
  recorte de 10 mil vértices, em que a matriz de bits ocupa 12,5 MB.

Fonte para citação no artigo: J. McAuley e J. Leskovec. *Learning to Discover Social
Circles in Ego Networks*. NIPS, 2012.

## Protocolo experimental

O protocolo completo está na Metodologia do artigo. Em resumo: os seis algoritmos
rodam sobre as 12 amostras (N = 100, 250, 500 e 1.000) e o recorte de 10 mil vértices,
nas duas representações, cada configuração 11 vezes seguidas; a primeira é o aquecimento
e é descartada. BFS e DFS partem da semente da própria instância (gravada no cabeçalho
do arquivo), o que dá 156 configurações. Nada precisa ser baixado.

```bash
python3 scripts/bateria.py      # grava results/log.csv do zero
python3 scripts/graficos.py     # results/figs/*.png e results/resumo.csv
```

| Arquivo | Conteúdo |
|---|---|
| `results/log.csv` | uma linha por execução: 2.090 linhas na bateria versionada |
| `results/maquina.txt` | CPU, memória, sistema, compilador e flags da máquina que rodou a bateria |
| `results/inviaveis.csv` | configurações que falharam (por exemplo, sem memória para a matriz); vazio na bateria versionada |
| `results/resumo.csv` | média e desvio padrão de tempo e memória por algoritmo, estrutura e N |
| `results/figs/tempo.png` | tempo × \|V\| + \|E\|, um painel por algoritmo, contra a referência O(V + E) |
| `results/figs/memoria.png` | memória de lista e matriz por tamanho de instância |

A bateria se recusa a rodar se `results/log.csv` já existir, para não misturar
execuções; mova ou apague o log antes de refazê-la.

O que a bateria versionada mostra (refeita com o recorte na #62; a bateria inteira leva
menos de um minuto):

- Com lista, todos os algoritmos acompanham a reta O(V + E) do menor ao maior grafo.
- Com a matriz de bits, o custo é V²/64 + E: nas amostras, o termo V²/64 é desprezível
  e a matriz fica perto da lista; no recorte ele passa a pesar, e a matriz fica de 2,2
  (bipartição) a 3,4 (BFS) vezes mais lenta.
- Na memória há um ponto de virada. As amostras, densas, cabem numa matriz de bits
  menor que a lista (0,3 a 0,5 vez); no recorte, com densidade de 0,38%, a matriz ocupa
  cerca de 13 MB, de 1,7 a 2,6 vezes a lista. No grafo completo, fora do protocolo
  desde a #59, ela passava de 800 MB.

## Fase II

Arestas com peso (#64), o modelo de custo pelos vizinhos em comum (#65), o Dijkstra
(#66) e a Clique Máxima exata (#67) e gulosa (#68), ligados ao programa na #69.

### Protocolo experimental da Fase II (#71)

O mesmo da Fase I, nas mesmas 13 instâncias e nas duas representações, para
`dijkstra` (a partir da semente da instância), `clique` (com o limite de tempo padrão
de 60 s) e `clique-gulosa`: 78 configurações. Os resultados ficam em `results/fase2/`,
separados dos da Fase I, que não mudam.

```bash
python3 scripts/bateria.py --fase 2     # grava results/fase2/ do zero (~35 s)
python3 scripts/graficos.py --fase 2    # results/fase2/resumo.csv e results/fase2/figs/
```

| Arquivo em `results/fase2/` | Conteúdo |
|---|---|
| `log.csv` | uma linha por execução: 858 linhas na bateria versionada |
| `maquina.txt` | a máquina que rodou a bateria da Fase II |
| `inviaveis.csv` | configurações que falharam; vazio na bateria versionada |
| `limite_tempo.csv` | cliques exatas que pararam no limite de tempo: não são falha, mas a resposta não é garantidamente a máxima; vazio na bateria versionada |
| `qualidade_clique.csv` | por instância e estrutura: tamanho da clique exata e da gulosa, nós visitados e a razão gulosa / exata |
| `resumo.csv` | média e desvio padrão de tempo e memória por algoritmo, estrutura e N |
| `figs/tempo.png` | tempo × \|V\| + \|E\|: Dijkstra contra a referência O((V + E) log V), clique exata e gulosa |
| `figs/clique.png` | exata × gulosa: tempo por N e qualidade da heurística |
| `figs/memoria.png` | lista × matriz no Dijkstra (matriz com peso) e na clique exata |
| `resultados.md` | os números da bateria e a leitura deles, para o artigo |
| `perguntas.md` | as respostas às perguntas de negócio da Fase II, com os comandos |
| `figs/camara_eco.png` | a clique máxima de `bfs_9487272_n1000` (10 perfis), para o artigo |

O que a bateria versionada mostra (detalhes em `results/fase2/resultados.md`):

- O Dijkstra com lista acompanha O((V + E) log V). A matriz com peso ocupa cerca de
  400 MB no recorte, 54,7 vezes a lista, e o Dijkstra fica 2,6 vezes mais lento nela.
- A clique exata terminou em todas as instâncias, inclusive no recorte, sem chegar
  perto do limite, e foi mais rápida que a gulosa. A gulosa achou a clique máxima em
  11 das 13 instâncias e errou por um vértice nas outras duas.
- A maior câmara de eco perfeita do recorte tem 27 perfis.

### Perguntas de negócio da Fase II (#72)

```bash
python3 scripts/caminhos.py      # menor atrito (Dijkstra) x menos saltos (BFS)
python3 scripts/camaras_eco.py   # quantas câmaras de eco perfeitas o recorte tem
python3 scripts/camaras_eco.py --input data/samples/bfs_9487272_n1000.txt \
        --figura results/fase2/figs/camara_eco.png   # a figura do artigo
```

Os dois rodam a CLI e conferem o resultado dela em Python, sem matplotlib (só a
figura precisa dele). Respostas em `results/fase2/perguntas.md`:

- O caminho de menor atrito usa em média 3,73 repasses, contra 2,71 do caminho de
  menos saltos, e chegar com o mínimo de repasses custaria 1,23 vez mais atrito.
- O recorte tem 8 cliques máximas de 27 perfis, variações de um mesmo núcleo de 24,
  e 44.981 câmaras maximais com pelo menos 10 perfis.

## Equipe

Cinco integrantes, com papéis de PO e Scrum Master rotativos:

| Papel | Responsabilidade |
|---|---|
| DEV1 | Engenharia de dados: dataset, parser, amostragem |
| DEV2 | Estruturas de dados: TAD Grafo, lista, matriz, medição de memória |
| DEV3 | Buscas: BFS, graus de separação, componentes, bipartição |
| DEV4 | Algoritmos estruturais e instrumentação: DFS, ciclos, Tarjan, logging |
| DEV5 | QA, experimentos e artigo |

## Entregas

- Aplicação em C executável localmente
- Artigo científico de 4 a 6 páginas no template SBC, em `docs/`
- Histórico de commits coerente com a evolução do projeto
