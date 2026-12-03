#include "bfs.h"
#include "bipartido.h"
#include "cli.h"
#include "clique.h"
#include "componentes.h"
#include "custo.h"
#include "cycles.h"
#include "dfs.h"
#include "dijkstra.h"
#include "dot.h"
#include "edgelist.h"
#include "graph.h"
#include "idmap.h"
#include "logger.h"
#include "memtrack.h"
#include "separacao.h"
#include "subgraph.h"
#include "tarjan.h"
#include "timer.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>

/* Protocolo experimental: 3 sementes x 4 tamanhos de amostra. */
static const size_t TAMANHOS[] = {100, 250, 500, 1000};
#define NUM_TAMANHOS (sizeof TAMANHOS / sizeof TAMANHOS[0])
#define NUM_SEMENTES 3

/* Número de vértices distintos entre as arestas lidas. */
static int contar_vertices(const EdgeList *el, size_t *v)
{
    IdMap m;
    idmap_iniciar(&m);
    size_t i;
    for (size_t e = 0; e < el->n; e++)
        if (!idmap_inserir(&m, el->arestas[e].origem, &i) ||
            !idmap_inserir(&m, el->arestas[e].destino, &i)) {
            idmap_liberar(&m);
            return 0;
        }
    *v = m.n;
    idmap_liberar(&m);
    return 1;
}

static void resumir(const char *caminho, const EdgeList *el, size_t v)
{
    printf("%s: %zu vértices, %zu arestas\n", caminho, v, el->n);
    if (el->duplicadas || el->lacos)
        printf("  descartadas: %zu duplicadas, %zu laços\n", el->duplicadas, el->lacos);
    if (el->malformadas)
        printf("  ignoradas: %zu linhas malformadas (a primeira na linha %zu)\n",
               el->malformadas, el->primeira_malformada);
}

/* Grava em `caminho` o subgrafo dos `n` primeiros vértices de um BFS sem
 * sentido a partir de `semente`, com a origem do arquivo no comentário.
 * `semente_rng` vai para o comentário quando a semente foi sorteada; NULL
 * quando ela foi escolhida (--recorte). Devolve o código de saída: 0, 1 em
 * erro, 2 se a semente alcança menos de `n` vértices. */
static int gravar_amostra(const Amostrador *a, const Opcoes *op, unsigned long long semente,
                          size_t n, const unsigned long long *semente_rng, const char *caminho)
{
    EdgeList sub;
    AmostraStatus st = subgraph_bfs(a, semente, n, &sub);
    if (st == AMOSTRA_SEMENTE_INEXISTENTE) {
        fprintf(stderr, "erro: a semente %llu não é vértice do grafo\n", semente);
        return 1;
    }
    if (st == AMOSTRA_COMPONENTE_PEQUENO) {
        fprintf(stderr, "aviso: a semente %llu alcança menos de %zu vértices; amostra pulada\n",
                semente, n);
        return 2;
    }
    if (st != AMOSTRA_OK) {
        fprintf(stderr, "erro: memória insuficiente para gerar a amostra\n");
        return 1;
    }

    char rng[64] = "";
    if (semente_rng)
        snprintf(rng, sizeof rng, "semente-rng: %llu\n", *semente_rng);
    char comentario[1024];
    snprintf(comentario, sizeof comentario,
             "subgrafo induzido pelos %zu primeiros vértices de um BFS sem sentido\n"
             "dataset: %s\n%ssemente: %llu\nN: %zu\narestas: %zu",
             n, op->entrada, rng, semente, n, sub.n);

    int codigo = 0;
    if (edgelist_gravar(caminho, &sub, comentario) != EDGELIST_OK) {
        fprintf(stderr, "erro: não foi possível gravar '%s' (a pasta existe?)\n", caminho);
        codigo = 1;
    } else {
        printf("%s: %zu vértices, %zu arestas\n", caminho, n, sub.n);
    }
    edgelist_liberar(&sub);
    return codigo;
}

/* Grava em op->pasta_amostras um arquivo por semente e tamanho. Devolve o
 * código de saída do programa. */
static int gerar_amostras(const EdgeList *el, const Opcoes *op)
{
    Amostrador a;
    if (subgraph_preparar(&a, el) != AMOSTRA_OK) {
        fprintf(stderr, "erro: memória insuficiente para preparar a amostragem\n");
        return 1;
    }

    unsigned long long sementes[NUM_SEMENTES];
    AmostraStatus st = subgraph_sortear_sementes(&a, op->semente_rng, NUM_SEMENTES, sementes);
    if (st != AMOSTRA_OK) {
        fprintf(stderr, "erro: %s\n", st == AMOSTRA_SEMENTES_INSUFICIENTES
                                          ? "o grafo tem menos vértices que o número de sementes"
                                          : "memória insuficiente para sortear as sementes");
        subgraph_liberar(&a);
        return 1;
    }

    int codigo = 0;
    for (size_t s = 0; s < NUM_SEMENTES && codigo != 1; s++) {
        for (size_t t = 0; t < NUM_TAMANHOS && codigo != 1; t++) {
            char caminho[1024];
            int c = snprintf(caminho, sizeof caminho, "%s/bfs_%llu_n%zu.txt",
                             op->pasta_amostras, sementes[s], TAMANHOS[t]);
            if (c < 0 || (size_t)c >= sizeof caminho) {
                fprintf(stderr, "erro: caminho longo demais em '%s'\n", op->pasta_amostras);
                codigo = 1;
                break;
            }
            int r = gravar_amostra(&a, op, sementes[s], TAMANHOS[t], &op->semente_rng, caminho);
            if (r != 0)
                codigo = r;
        }
    }

    subgraph_liberar(&a);
    return codigo;
}

/* --recorte (#59): um único subgrafo de op->recorte vértices, a partir da
 * semente escolhida em --source, gravado em --output. É assim que se gera o
 * recorte versionado que substitui o grafo completo no protocolo. */
static int gerar_recorte(const EdgeList *el, const Opcoes *op)
{
    Amostrador a;
    if (subgraph_preparar(&a, el) != AMOSTRA_OK) {
        fprintf(stderr, "erro: memória insuficiente para preparar a amostragem\n");
        return 1;
    }
    int codigo = gravar_amostra(&a, op, op->origem, op->recorte, NULL, op->saida);
    subgraph_liberar(&a);
    return codigo;
}

/*
 * Medição de cada execução de --algo (#25, RF03), como fixado no protocolo da
 * Metodologia do artigo (#26):
 *   tempo_ms    só o algoritmo, sem a leitura e a montagem do grafo;
 *   memoria_kb  pico do memtrack da montagem do grafo até o fim do algoritmo,
 *               descontado o que já existia antes (o grafo entra na conta,
 *               porque é o que diferencia lista de matriz).
 * Quem executa chama mt_reset_peak() e guarda mt_current_bytes() antes de
 * graph_build, e lê mt_peak_bytes() assim que o algoritmo termina.
 * Cada execução acrescenta uma linha a op->log; devolve 0 se não conseguiu.
 */
static int registrar(const Opcoes *op, const Graph *g, const char *algoritmo, double tempo_ms,
                     size_t pico_bytes, size_t base_bytes)
{
    double memoria_kb = (double)(pico_bytes - base_bytes) / 1024.0;
    printf("  tempo: %.3f ms | memória: %.1f KB (execução %u)\n", tempo_ms, memoria_kb,
           op->execucao);

    LogRegistro r = {op->entrada, graph_num_vertices(g), graph_num_edges(g),
                     graph_rep_name(graph_rep(g)), algoritmo, tempo_ms, memoria_kb,
                     op->execucao};
    if (log_registrar(op->log, &r) != LOG_OK) {
        fprintf(stderr, "erro: não foi possível gravar em '%s' (a pasta existe?)\n", op->log);
        return 0;
    }
    return 1;
}

/* Quantos vértices estão a cada distância da origem. `hist` tem dist_max + 1
 * posições. */
static void histograma(const BfsResultado *r, size_t *hist)
{
    for (size_t d = 0; d <= r->dist_max; d++)
        hist[d] = 0;
    for (size_t v = 0; v < r->n; v++)
        if (r->visitado[v])
            hist[r->dist[v]]++;
}

/*
 * --dot (Graphviz): o grafo da visão usada pelo algoritmo, com o resultado
 * destacado. As cores de categoria são as da paleta categórica validada; o
 * vermelho (DOT_COR_DESTAQUE) fica reservado para o que o algoritmo aponta.
 * O desenho é feito depois de registrar(), então não entra no tempo nem na
 * memória medidos.
 */
static const char *const PALETA[] = {"#2a78d6", "#eb6834", "#1baf7a", "#eda100",
                                     "#e87ba4", "#008300", "#4a3aa7"};
#define NUM_PALETA (sizeof PALETA / sizeof PALETA[0])
/* vetor, e não texto literal: o endereço é único, então dá para comparar ponteiros */
static const char COR_OUTROS[] = "#c3c2b7";

typedef struct {
    const char **cor;
    unsigned char *destaque;
    DotAresta *arestas;
    size_t num_arestas;
} Desenho;

static void desenho_liberar(Desenho *d)
{
    mt_free(d->cor);
    mt_free(d->destaque);
    mt_free(d->arestas);
}

static int desenho_iniciar(Desenho *d, size_t n, size_t max_arestas)
{
    d->cor = mt_calloc(n ? n : 1, sizeof *d->cor);
    d->destaque = mt_calloc(n ? n : 1, 1);
    d->arestas = mt_malloc((max_arestas ? max_arestas : 1) * sizeof *d->arestas);
    d->num_arestas = 0;
    if (d->cor && d->destaque && d->arestas)
        return 1;
    desenho_liberar(d);
    fprintf(stderr, "erro: memória insuficiente para o desenho\n");
    return 0;
}

static void desenho_aresta(Desenho *d, size_t u, size_t v)
{
    d->arestas[d->num_arestas].u = u;
    d->arestas[d->num_arestas].v = v;
    d->num_arestas++;
}

/* Grava op->dot com o desenho (NULL = só o grafo) e o libera. Devolve 0 se
 * falhar, já avisando. */
static int gravar_dot(const Opcoes *op, const Graph *g, const IdMap *ids, Desenho *d,
                      const char *titulo)
{
    size_t n = graph_num_vertices(g);
    if (n > 1000)
        fprintf(stderr, "aviso: %zu vértices; o desenho em '%s' só é legível em grafos pequenos\n",
                n, op->dot);
    DotEstilo e = {NULL, NULL, NULL, 0};
    if (d) {
        e.cor = d->cor;
        e.destaque = d->destaque;
        e.arestas = d->arestas;
        e.num_arestas = d->num_arestas;
    }
    int ok = dot_gravar(op->dot, g, ids, &e, titulo) == DOT_OK;
    if (ok)
        printf("  desenho (Graphviz): %s\n", op->dot);
    else
        fprintf(stderr, "erro: não foi possível gravar '%s'\n", op->dot);
    if (d)
        desenho_liberar(d);
    return ok;
}

/* BFS: alcançados em azul, origem destacada, árvore do BFS em vermelho. */
static int desenhar_bfs(const Opcoes *op, const Graph *g, const IdMap *ids,
                        const BfsResultado *r, size_t origem)
{
    if (!op->dot)
        return 1;
    Desenho d;
    if (!desenho_iniciar(&d, r->n, r->n))
        return 0;
    for (size_t v = 0; v < r->n; v++)
        if (r->visitado[v]) {
            d.cor[v] = PALETA[0];
            if (r->pred[v] != BFS_NENHUM)
                desenho_aresta(&d, r->pred[v], v);
        }
    d.destaque[origem] = 1;
    char titulo[128];
    snprintf(titulo, sizeof titulo, "BFS a partir de %llu: alcançados e árvore do BFS",
             idmap_original(ids, origem));
    return gravar_dot(op, g, ids, &d, titulo);
}

/* DFS: a árvore da origem em azul (pelo teorema dos parênteses, v está nela
 * se o seu intervalo cabe no da origem), origem destacada. */
static int desenhar_dfs(const Opcoes *op, const Graph *g, const IdMap *ids,
                        const DfsResultado *r, size_t origem)
{
    if (!op->dot)
        return 1;
    Desenho d;
    if (!desenho_iniciar(&d, r->n, 0))
        return 0;
    for (size_t v = 0; v < r->n; v++)
        if (r->descoberta[origem] <= r->descoberta[v] && r->finalizacao[v] <= r->finalizacao[origem])
            d.cor[v] = PALETA[0];
    d.destaque[origem] = 1;
    char titulo[128];
    snprintf(titulo, sizeof titulo, "DFS a partir de %llu: árvore da origem",
             idmap_original(ids, origem));
    return gravar_dot(op, g, ids, &d, titulo);
}

/* Componentes: os maiores (com mais de um vértice), cada um numa cor da
 * paleta; os demais em cinza; os unitários sem cor. */
static int desenhar_componentes(const Opcoes *op, const Graph *g, const IdMap *ids,
                                const ComponentesResultado *r, const char *tipo)
{
    if (!op->dot)
        return 1;
    Desenho d;
    const char **cor_comp = mt_calloc(r->num_componentes ? r->num_componentes : 1, sizeof *cor_comp);
    if (!cor_comp || !desenho_iniciar(&d, r->n, 0)) {
        mt_free(cor_comp);
        return 0;
    }
    for (size_t c = 0; c < r->num_componentes; c++)
        if (r->tamanho[c] > 1)
            cor_comp[c] = COR_OUTROS;
    for (size_t i = 0; i < NUM_PALETA; i++) {   /* os maiores, do maior para o menor */
        size_t melhor = SIZE_MAX;
        for (size_t c = 0; c < r->num_componentes; c++)
            if (cor_comp[c] == COR_OUTROS && (melhor == SIZE_MAX || r->tamanho[c] > r->tamanho[melhor]))
                melhor = c;
        if (melhor == SIZE_MAX)
            break;
        cor_comp[melhor] = PALETA[i];
    }
    for (size_t v = 0; v < r->n; v++)
        d.cor[v] = cor_comp[r->componente[v]];
    mt_free(cor_comp);
    char titulo[160];
    snprintf(titulo, sizeof titulo, "Componentes %s: os %zu maiores em cores, os demais em cinza",
             tipo, NUM_PALETA);
    return gravar_dot(op, g, ids, &d, titulo);
}

/* Ciclos: o ciclo de exemplo em vermelho. */
static int desenhar_ciclos(const Opcoes *op, const Graph *g, const IdMap *ids,
                           const CiclosResultado *r)
{
    if (!op->dot)
        return 1;
    Desenho d;
    if (!desenho_iniciar(&d, graph_num_vertices(g), r->tam_ciclo))
        return 0;
    for (size_t i = 0; i < r->tam_ciclo; i++) {
        d.destaque[r->ciclo[i]] = 1;
        desenho_aresta(&d, r->ciclo[i], r->ciclo[(i + 1) % r->tam_ciclo]);
    }
    return gravar_dot(op, g, ids, &d,
                      r->tem_ciclo ? "Ciclos: o ciclo de exemplo em vermelho" : "Ciclos: nenhum");
}

/* Bipartição: os dois lados em duas cores; se não for bipartido, o ciclo
 * ímpar em vermelho. */
static int desenhar_bipartido(const Opcoes *op, const Graph *g, const IdMap *ids,
                              const BipartidoResultado *r)
{
    if (!op->dot)
        return 1;
    Desenho d;
    if (!desenho_iniciar(&d, r->n, r->tam_ciclo))
        return 0;
    for (size_t v = 0; v < r->n; v++)
        d.cor[v] = PALETA[r->cor[v]];
    for (size_t i = 0; i < r->tam_ciclo; i++) {
        d.destaque[r->ciclo_impar[i]] = 1;
        desenho_aresta(&d, r->ciclo_impar[i], r->ciclo_impar[(i + 1) % r->tam_ciclo]);
    }
    return gravar_dot(op, g, ids, &d,
                      r->bipartido ? "Bipartição: bipartido, um lado em cada cor"
                                   : "Bipartição: não bipartido; ciclo ímpar em vermelho");
}

/* Articulação: vértices de articulação com borda vermelha, pontes em vermelho. */
static int desenhar_articulacao(const Opcoes *op, const Graph *g, const IdMap *ids,
                                const TarjanResultado *r)
{
    if (!op->dot)
        return 1;
    Desenho d;
    if (!desenho_iniciar(&d, r->n, r->num_pontes))
        return 0;
    for (size_t v = 0; v < r->n; v++)
        d.destaque[v] = r->eh_articulacao[v];
    for (size_t i = 0; i < r->num_pontes; i++)
        desenho_aresta(&d, r->pontes[i].u, r->pontes[i].v);
    return gravar_dot(op, g, ids, &d, "Pontes e vértices de articulação em vermelho");
}

/* Dijkstra: alcançados em azul, origem destacada; com --target, o caminho de
 * menor atrito em vermelho (vértices com borda grossa), sem --target, a
 * árvore de caminhos mínimos em vermelho. */
static int desenhar_dijkstra(const Opcoes *op, const Graph *g, const IdMap *ids,
                             const DijkstraResultado *r, const size_t *caminho, size_t tam)
{
    if (!op->dot)
        return 1;
    Desenho d;
    if (!desenho_iniciar(&d, r->n, caminho ? tam : r->n))
        return 0;
    for (size_t v = 0; v < r->n; v++)
        if (r->dist[v] != DIJKSTRA_INF) {
            d.cor[v] = PALETA[0];
            if (!caminho && r->pred[v] != DIJKSTRA_NENHUM)
                desenho_aresta(&d, r->pred[v], v);
        }
    for (size_t i = 0; caminho && i < tam; i++) {
        d.destaque[caminho[i]] = 1;
        if (i + 1 < tam)
            desenho_aresta(&d, caminho[i], caminho[i + 1]);
    }
    d.destaque[r->origem] = 1;
    char titulo[160];
    if (caminho)
        snprintf(titulo, sizeof titulo, "Dijkstra: caminho de menor atrito de %llu até %llu",
                 idmap_original(ids, r->origem), idmap_original(ids, caminho[tam - 1]));
    else
        snprintf(titulo, sizeof titulo, "Dijkstra a partir de %llu: alcançados e caminhos mínimos",
                 idmap_original(ids, r->origem));
    return gravar_dot(op, g, ids, &d, titulo);
}

/* Clique: os vértices da clique coloridos e com borda grossa, as arestas
 * entre eles em vermelho. */
static int desenhar_clique(const Opcoes *op, const Graph *g, const IdMap *ids,
                           const CliqueResultado *r, const char *titulo)
{
    if (!op->dot)
        return 1;
    Desenho d;
    if (!desenho_iniciar(&d, r->n, r->tam * (r->tam ? r->tam - 1 : 0) / 2))
        return 0;
    for (size_t i = 0; i < r->tam; i++) {
        d.cor[r->clique[i]] = PALETA[1];
        d.destaque[r->clique[i]] = 1;
        for (size_t j = i + 1; j < r->tam; j++)
            desenho_aresta(&d, r->clique[i], r->clique[j]);
    }
    return gravar_dot(op, g, ids, &d, titulo);
}

/* --algo bfs: BFS na visão direcionada a partir de --source. Mostra o alcance
 * e, com --output, grava o histograma de distâncias em CSV. Devolve o código
 * de saída do programa. */
static int executar_bfs(const EdgeList *el, const Opcoes *op)
{
    if (!op->tem_origem) {
        fprintf(stderr, "erro: --algo bfs precisa de --source <id>\n");
        return 1;
    }
    GraphRep rep = op->estrutura == ESTRUTURA_MATRIZ ? GRAPH_MATRIX : GRAPH_LIST;
    IdMap ids;
    idmap_iniciar(&ids);
    Graph *g;
    mt_reset_peak();
    size_t base = mt_current_bytes();
    if (graph_build(el, &ids, rep, GRAPH_DIRECTED, &g) != GRAPH_OK) {
        fprintf(stderr, "erro: memória insuficiente para montar o grafo como %s\n",
                graph_rep_name(rep));
        idmap_liberar(&ids);
        return 1;
    }

    int codigo = 1;
    size_t origem;
    BfsResultado r;
    size_t *hist = NULL;
    if (!idmap_buscar(&ids, op->origem, &origem)) {
        fprintf(stderr, "erro: o vértice %llu não existe no grafo\n", op->origem);
        goto fim;
    }
    Timer *cron = timer_criar();
    if (!cron) {
        fprintf(stderr, "erro: memória insuficiente para o cronômetro\n");
        goto fim;
    }
    timer_iniciar(cron);
    BfsStatus bs = bfs_executar(g, origem, &r);
    double ms = timer_parar_ms(cron);
    size_t pico = mt_peak_bytes();
    timer_destruir(cron);
    if (bs != BFS_OK) {
        fprintf(stderr, "erro: memória insuficiente para o BFS\n");
        goto fim;
    }
    hist = mt_malloc((r.dist_max + 1) * sizeof *hist);
    if (!hist) {
        fprintf(stderr, "erro: memória insuficiente para o histograma\n");
        bfs_liberar(&r);
        goto fim;
    }
    histograma(&r, hist);

    size_t n = graph_num_vertices(g);
    printf("BFS a partir de %llu (%s, visão direcionada)\n", op->origem, graph_rep_name(rep));
    printf("  alcançados: %zu de %zu vértices (%.2f%%)\n", r.alcancados, n,
           100.0 * (double)r.alcancados / (double)n);
    printf("  excentricidade: %zu\n", r.dist_max);
    printf("  distância média: %.4f\n", r.dist_media);
    for (size_t d = 1; d <= r.dist_max; d++)
        printf("  %zu salto(s): %zu vértices\n", d, hist[d]);

    codigo = registrar(op, g, "bfs", ms, pico, base) ? 0 : 1;
    if (!desenhar_bfs(op, g, &ids, &r, origem))
        codigo = 1;
    if (op->saida) {
        FILE *f = fopen(op->saida, "w");
        if (!f) {
            fprintf(stderr, "erro: não foi possível gravar '%s'\n", op->saida);
            codigo = 1;
        } else {
            fprintf(f, "distancia,vertices\n");
            for (size_t d = 0; d <= r.dist_max; d++)
                fprintf(f, "%zu,%zu\n", d, hist[d]);
            fclose(f);
        }
    }
    mt_free(hist);
    bfs_liberar(&r);
fim:
    graph_destroy(g);
    idmap_liberar(&ids);
    return codigo;
}

/* Até este tamanho, --algo separacao também calcula diâmetro e distância média
 * exatos (BFS de todos os vértices). Cobre todas as amostras de data/samples. */
#define SEPARACAO_LIMITE_EXATO 5000

/* Grava <prefixo>_histograma.csv e <prefixo>_perfis.csv. */
static int gravar_separacao(const char *prefixo, const SeparacaoResultado *r, const IdMap *ids)
{
    char caminho[1024];
    int c = snprintf(caminho, sizeof caminho, "%s_histograma.csv", prefixo);
    FILE *f = (c > 0 && (size_t)c < sizeof caminho) ? fopen(caminho, "w") : NULL;
    if (!f) {
        fprintf(stderr, "erro: não foi possível gravar '%s'\n", caminho);
        return 0;
    }
    /* pares_rede: pares (perfil, vértice alcançado) a essa distância;
     * perfis_influenciador: perfis cujo influenciador mais próximo está a essa distância */
    fprintf(f, "saltos,pares_rede,perfis_influenciador\n");
    for (size_t d = 1; d <= r->diametro_estimado; d++)
        fprintf(f, "%zu,%zu,%zu\n", d, r->hist_rede[d], r->hist_influenciador[d]);
    fclose(f);

    c = snprintf(caminho, sizeof caminho, "%s_perfis.csv", prefixo);
    f = (c > 0 && (size_t)c < sizeof caminho) ? fopen(caminho, "w") : NULL;
    if (!f) {
        fprintf(stderr, "erro: não foi possível gravar '%s'\n", caminho);
        return 0;
    }
    fprintf(f, "perfil,alcancados,excentricidade,dist_media,dist_influenciador_mais_proximo,"
               "influenciadores_alcancados,dist_media_influenciadores\n");
    for (size_t i = 0; i < r->num_perfis; i++) {
        const SeparacaoPerfil *p = &r->perfis[i];
        fprintf(f, "%llu,%zu,%zu,%.4f,", idmap_original(ids, p->vertice), p->alcancados,
                p->excentricidade, p->dist_media);
        if (p->dist_influenciador == SIZE_MAX)
            fprintf(f, ",");   /* nenhum influenciador alcançável: campo vazio */
        else
            fprintf(f, "%zu,", p->dist_influenciador);
        fprintf(f, "%zu,%.4f\n", p->influenciadores_alcancados, p->dist_media_influenciadores);
    }
    fclose(f);
    return 1;
}

/* --algo separacao: graus de separação entre perfis comuns e influenciadores
 * (#17), na visão direcionada. Devolve o código de saída do programa. */
static int executar_separacao(const EdgeList *el, const Opcoes *op)
{
    GraphRep rep = op->estrutura == ESTRUTURA_MATRIZ ? GRAPH_MATRIX : GRAPH_LIST;
    IdMap ids;
    idmap_iniciar(&ids);
    Graph *g;
    mt_reset_peak();
    size_t base = mt_current_bytes();
    if (graph_build(el, &ids, rep, GRAPH_DIRECTED, &g) != GRAPH_OK) {
        fprintf(stderr, "erro: memória insuficiente para montar o grafo como %s\n",
                graph_rep_name(rep));
        idmap_liberar(&ids);
        return 1;
    }

    Timer *cron = timer_criar();
    if (!cron) {
        fprintf(stderr, "erro: memória insuficiente para o cronômetro\n");
        graph_destroy(g);
        idmap_liberar(&ids);
        return 1;
    }
    /* o cálculo exato, feito à parte nas amostras pequenas, fica fora da medição */
    SeparacaoResultado r;
    timer_iniciar(cron);
    SeparacaoStatus st = separacao_analisar(g, SEPARACAO_FRACAO_PADRAO, SEPARACAO_PERFIS_PADRAO,
                                            op->semente_rng, &r);
    double ms = timer_parar_ms(cron);
    size_t pico = mt_peak_bytes();
    timer_destruir(cron);
    if (st != SEPARACAO_OK) {
        fprintf(stderr, "erro: %s\n", st == SEPARACAO_ERRO_MEMORIA
                                          ? "memória insuficiente para a análise"
                                          : "o grafo não tem perfis comuns para analisar");
        graph_destroy(g);
        idmap_liberar(&ids);
        return 1;
    }

    size_t n = graph_num_vertices(g);
    printf("Graus de separação (%s, visão direcionada, semente %llu)\n", graph_rep_name(rep),
           op->semente_rng);
    printf("  influenciadores: %zu (%.0f%% com mais seguidores; pelo menos %zu seguidores)\n",
           r.num_influenciadores, 100.0 * SEPARACAO_FRACAO_PADRAO, r.grau_entrada_corte);
    printf("  perfis comuns analisados: %zu\n", r.num_perfis);
    printf("  perfis que não alcançam nenhum influenciador: %zu (%.2f%%)\n",
           r.perfis_sem_influenciador, 100.0 * (double)r.perfis_sem_influenciador / (double)r.num_perfis);
    printf("  distância média perfil comum -> influenciador mais próximo: %.4f\n",
           r.dist_media_influenciador);
    printf("  distância média perfil comum -> influenciadores (todos os alcançados): %.4f\n",
           r.dist_media_conjunto);
    printf("  distância média geral da rede (a partir dos perfis): %.4f\n", r.dist_media_rede);
    printf("  diâmetro estimado (maior excentricidade entre os perfis): %zu\n",
           r.diametro_estimado);

    int codigo = 0;
    if (n <= SEPARACAO_LIMITE_EXATO) {
        size_t diam;
        double media;
        if (separacao_exato(g, &diam, &media) == SEPARACAO_OK)
            printf("  exato (BFS de todos os %zu vértices): diâmetro %zu, distância média %.4f\n",
                   n, diam, media);
        else {
            fprintf(stderr, "erro: memória insuficiente para o cálculo exato\n");
            codigo = 1;
        }
    }
    if (op->saida && !gravar_separacao(op->saida, &r, &ids))
        codigo = 1;
    if (!registrar(op, g, "separacao", ms, pico, base))
        codigo = 1;

    separacao_liberar(&r);
    graph_destroy(g);
    idmap_liberar(&ids);
    return codigo;
}

/* --algo componentes (#18): fortemente conexos (visão direcionada), que
 * respondem quem alcança quem, e fracamente conexos (visão simetrizada), que
 * respondem se a rede é uma peça só. Cada um vira uma linha no log.
 * Devolve o código de saída do programa. */
static int executar_componentes(const EdgeList *el, const Opcoes *op)
{
    static const struct {
        GraphView view;
        const char *algoritmo;   /* nome no log */
        const char *titulo;
        const char *unitarios;   /* o que um componente unitário significa */
    } TIPOS[] = {
        {GRAPH_DIRECTED, "componentes_fortes", "fortemente conexos",
         "usuários cujo conteúdo não volta a circular até eles"},
        {GRAPH_SYMMETRIC, "componentes_fracos", "fracamente conexos",
         "usuários sem nenhuma ligação"},
    };
    GraphRep rep = op->estrutura == ESTRUTURA_MATRIZ ? GRAPH_MATRIX : GRAPH_LIST;

    FILE *csv = NULL;
    if (op->saida) {
        csv = fopen(op->saida, "w");
        if (!csv) {
            fprintf(stderr, "erro: não foi possível gravar '%s'\n", op->saida);
            return 1;
        }
        fprintf(csv, "tipo,tamanho,componentes\n");
    }

    int codigo = 0;
    for (size_t t = 0; t < sizeof TIPOS / sizeof TIPOS[0] && codigo != 1; t++) {
        mt_reset_peak();
        size_t base = mt_current_bytes();

        IdMap ids;
        idmap_iniciar(&ids);
        Graph *g;
        if (graph_build(el, &ids, rep, TIPOS[t].view, &g) != GRAPH_OK) {
            fprintf(stderr, "erro: memória insuficiente para montar o grafo como %s\n",
                    graph_rep_name(rep));
            idmap_liberar(&ids);
            codigo = 1;
            break;
        }

        Timer *cron = timer_criar();
        ComponentesResultado r;
        ComponentesStatus st = COMPONENTES_ERRO_MEMORIA;
        double ms = 0;
        if (cron) {
            timer_iniciar(cron);
            st = componentes_executar(g, &r);
            ms = timer_parar_ms(cron);
            timer_destruir(cron);
        }
        size_t pico = mt_peak_bytes();

        ComponentesFaixa *faixas = NULL;
        size_t k = 0;
        if (st != COMPONENTES_OK || componentes_distribuicao(&r, &faixas, &k) != COMPONENTES_OK) {
            fprintf(stderr, "erro: memória insuficiente para os componentes\n");
            if (st == COMPONENTES_OK)
                componentes_liberar(&r);
            graph_destroy(g);
            idmap_liberar(&ids);
            codigo = 1;
            break;
        }

        size_t n = graph_num_vertices(g);
        printf("Componentes %s (%s, visão %s)\n", TIPOS[t].titulo, graph_rep_name(rep),
               graph_view_name(TIPOS[t].view));
        printf("  componentes: %zu\n", r.num_componentes);
        printf("  gigante: %zu de %zu vértices (%.2f%%)\n", r.tamanho_gigante, n,
               n ? 100.0 * (double)r.tamanho_gigante / (double)n : 0.0);
        printf("  unitários: %zu (%s)\n", r.unitarios, TIPOS[t].unitarios);
        printf("  tamanhos:");
        for (size_t i = 0; i < k && i < 6; i++)
            printf("%s %zu (x%zu)", i ? "," : "", faixas[i].tamanho, faixas[i].quantidade);
        printf("%s\n", k > 6 ? ", ..." : "");

        if (csv)
            for (size_t i = 0; i < k; i++)
                fprintf(csv, "%s,%zu,%zu\n", t == 0 ? "fortes" : "fracos", faixas[i].tamanho,
                        faixas[i].quantidade);

        if (!registrar(op, g, TIPOS[t].algoritmo, ms, pico, base))
            codigo = 1;
        if (t == 0 && !desenhar_componentes(op, g, &ids, &r, TIPOS[t].titulo))
            codigo = 1;

        mt_free(faixas);
        componentes_liberar(&r);
        graph_destroy(g);
        idmap_liberar(&ids);
    }

    if (csv && fclose(csv) != 0 && codigo == 0) {
        fprintf(stderr, "erro: não foi possível gravar '%s'\n", op->saida);
        codigo = 1;
    }
    return codigo;
}

/* Começa a medição (RF03: o pico conta a partir daqui) e monta o grafo na
 * visão pedida. Devolve 0 se faltar memória, já avisando. */
static int montar_grafo(const EdgeList *el, const Opcoes *op, GraphView view, IdMap *ids,
                        Graph **g, size_t *base)
{
    GraphRep rep = op->estrutura == ESTRUTURA_MATRIZ ? GRAPH_MATRIX : GRAPH_LIST;
    idmap_iniciar(ids);
    mt_reset_peak();
    *base = mt_current_bytes();
    if (graph_build(el, ids, rep, view, g) != GRAPH_OK) {
        fprintf(stderr, "erro: memória insuficiente para montar o grafo como %s\n",
                graph_rep_name(rep));
        idmap_liberar(ids);
        return 0;
    }
    return 1;
}

/* Mostra até `max` vértices de uma sequência, pelos IDs originais. */
static void imprimir_vertices(const IdMap *ids, const size_t *v, size_t k, size_t max,
                              const char *sep)
{
    for (size_t i = 0; i < k && i < max; i++)
        printf("%s%llu", i ? sep : "", idmap_original(ids, v[i]));
    if (k > max)
        printf("%s... (%zu no total)", sep, k);
}

/* Sem --algo, com --dot: só o grafo, na visão direcionada. */
static int desenhar_grafo(const EdgeList *el, const Opcoes *op)
{
    IdMap ids;
    Graph *g;
    size_t base;
    if (!montar_grafo(el, op, GRAPH_DIRECTED, &ids, &g, &base))
        return 1;
    int ok = gravar_dot(op, g, &ids, NULL, NULL);
    graph_destroy(g);
    idmap_liberar(&ids);
    return ok ? 0 : 1;
}

/* --algo dfs (#15): floresta da DFS na visão direcionada. A primeira árvore
 * parte de --source (ou do primeiro vértice do arquivo, sem --source). Com
 * --output, grava os tempos de descoberta e finalização de cada vértice. */
static int executar_dfs(const EdgeList *el, const Opcoes *op)
{
    IdMap ids;
    Graph *g;
    size_t base;
    if (!montar_grafo(el, op, GRAPH_DIRECTED, &ids, &g, &base))
        return 1;

    int codigo = 1;
    size_t origem = 0;
    if (op->tem_origem && !idmap_buscar(&ids, op->origem, &origem)) {
        fprintf(stderr, "erro: o vértice %llu não existe no grafo\n", op->origem);
        goto fim;
    }
    Timer *cron = timer_criar();
    if (!cron) {
        fprintf(stderr, "erro: memória insuficiente para o cronômetro\n");
        goto fim;
    }
    DfsResultado r;
    timer_iniciar(cron);
    DfsStatus st = dfs_executar(g, origem, &r);
    double ms = timer_parar_ms(cron);
    size_t pico = mt_peak_bytes();
    timer_destruir(cron);
    if (st != DFS_OK) {
        fprintf(stderr, "erro: %s\n", st == DFS_ERRO_ORIGEM ? "o grafo não tem vértices"
                                                            : "memória insuficiente para a DFS");
        goto fim;
    }

    size_t n = graph_num_vertices(g);
    printf("DFS a partir de %llu (%s, visão direcionada)\n", idmap_original(&ids, origem),
           graph_rep_name(graph_rep(g)));
    printf("  alcançados a partir da origem: %zu de %zu vértices (%.2f%%)\n", r.alcancados, n,
           100.0 * (double)r.alcancados / (double)n);
    printf("  árvores na floresta da DFS: %zu\n", r.arvores);

    codigo = registrar(op, g, "dfs", ms, pico, base) ? 0 : 1;
    if (!desenhar_dfs(op, g, &ids, &r, origem))
        codigo = 1;
    if (op->saida) {
        FILE *f = fopen(op->saida, "w");
        if (!f) {
            fprintf(stderr, "erro: não foi possível gravar '%s'\n", op->saida);
            codigo = 1;
        } else {
            fprintf(f, "vertice,descoberta,finalizacao\n");
            for (size_t v = 0; v < n; v++)
                fprintf(f, "%llu,%zu,%zu\n", idmap_original(&ids, v), r.descoberta[v],
                        r.finalizacao[v]);
            fclose(f);
        }
    }
    dfs_liberar(&r);
fim:
    graph_destroy(g);
    idmap_liberar(&ids);
    return codigo;
}

/* --algo ciclos (#19): classificação das arestas e um ciclo de exemplo, na
 * visão direcionada. Com --output, grava o ciclo de exemplo, um vértice por
 * linha, na ordem dos repasses. */
static int executar_ciclos(const EdgeList *el, const Opcoes *op)
{
    IdMap ids;
    Graph *g;
    size_t base;
    if (!montar_grafo(el, op, GRAPH_DIRECTED, &ids, &g, &base))
        return 1;

    int codigo = 1;
    Timer *cron = timer_criar();
    if (!cron) {
        fprintf(stderr, "erro: memória insuficiente para o cronômetro\n");
        goto fim;
    }
    CiclosResultado r;
    timer_iniciar(cron);
    CiclosStatus st = ciclos_executar(g, &r);
    double ms = timer_parar_ms(cron);
    size_t pico = mt_peak_bytes();
    timer_destruir(cron);
    if (st != CICLOS_OK) {
        fprintf(stderr, "erro: memória insuficiente para a detecção de ciclos\n");
        goto fim;
    }

    printf("Detecção de ciclos (%s, visão direcionada)\n", graph_rep_name(graph_rep(g)));
    printf("  tem ciclo: %s\n", r.tem_ciclo ? "sim" : "não");
    printf("  arestas: %zu de árvore, %zu de retorno, %zu de avanço, %zu cruzadas\n", r.arvore,
           r.retorno, r.avanco, r.cruzada);
    if (r.tem_ciclo) {
        printf("  exemplo (%zu vértices): ", r.tam_ciclo);
        imprimir_vertices(&ids, r.ciclo, r.tam_ciclo, 12, " -> ");
        printf(" -> %llu\n", idmap_original(&ids, r.ciclo[0]));
    }

    codigo = registrar(op, g, "ciclos", ms, pico, base) ? 0 : 1;
    if (!desenhar_ciclos(op, g, &ids, &r))
        codigo = 1;
    if (op->saida) {
        FILE *f = fopen(op->saida, "w");
        if (!f) {
            fprintf(stderr, "erro: não foi possível gravar '%s'\n", op->saida);
            codigo = 1;
        } else {
            fprintf(f, "posicao,vertice\n");
            for (size_t i = 0; i < r.tam_ciclo; i++)
                fprintf(f, "%zu,%llu\n", i, idmap_original(&ids, r.ciclo[i]));
            fclose(f);
        }
    }
    ciclos_liberar(&r);
fim:
    graph_destroy(g);
    idmap_liberar(&ids);
    return codigo;
}

/* --algo bipartido (#20): verificação de bipartição na visão simetrizada. Com
 * --output, grava a cor de cada vértice. */
static int executar_bipartido(const EdgeList *el, const Opcoes *op)
{
    IdMap ids;
    Graph *g;
    size_t base;
    if (!montar_grafo(el, op, GRAPH_SYMMETRIC, &ids, &g, &base))
        return 1;

    int codigo = 1;
    Timer *cron = timer_criar();
    if (!cron) {
        fprintf(stderr, "erro: memória insuficiente para o cronômetro\n");
        goto fim;
    }
    BipartidoResultado r;
    timer_iniciar(cron);
    BipartidoStatus st = bipartido_executar(g, &r);
    double ms = timer_parar_ms(cron);
    size_t pico = mt_peak_bytes();
    timer_destruir(cron);
    if (st != BIPARTIDO_OK) {
        fprintf(stderr, "erro: memória insuficiente para a verificação de bipartição\n");
        goto fim;
    }

    printf("Bipartição (%s, visão simetrizada)\n", graph_rep_name(graph_rep(g)));
    printf("  bipartido: %s\n", r.bipartido ? "sim" : "não");
    if (r.bipartido) {
        printf("  lados: %zu e %zu vértices\n", r.lado[0], r.lado[1]);
    } else {
        printf("  ciclo ímpar (%zu vértices): ", r.tam_ciclo);
        imprimir_vertices(&ids, r.ciclo_impar, r.tam_ciclo, 12, " - ");
        printf(" - %llu\n", idmap_original(&ids, r.ciclo_impar[0]));
    }

    codigo = registrar(op, g, "bipartido", ms, pico, base) ? 0 : 1;
    if (!desenhar_bipartido(op, g, &ids, &r))
        codigo = 1;
    if (op->saida) {
        FILE *f = fopen(op->saida, "w");
        if (!f) {
            fprintf(stderr, "erro: não foi possível gravar '%s'\n", op->saida);
            codigo = 1;
        } else {
            fprintf(f, "vertice,cor\n");
            for (size_t v = 0; v < r.n; v++)
                fprintf(f, "%llu,%u\n", idmap_original(&ids, v), (unsigned)r.cor[v]);
            fclose(f);
        }
    }
    bipartido_liberar(&r);
fim:
    graph_destroy(g);
    idmap_liberar(&ids);
    return codigo;
}

/* --algo articulacao (#21): pontes e vértices de articulação na visão
 * simetrizada, com o ranking por impacto de fragmentação. Com --output, grava
 * todas as articulações, da de maior impacto para a de menor. */
static int executar_articulacao(const EdgeList *el, const Opcoes *op)
{
    IdMap ids;
    Graph *g;
    size_t base;
    if (!montar_grafo(el, op, GRAPH_SYMMETRIC, &ids, &g, &base))
        return 1;

    int codigo = 1;
    Timer *cron = timer_criar();
    if (!cron) {
        fprintf(stderr, "erro: memória insuficiente para o cronômetro\n");
        goto fim;
    }
    TarjanResultado r;
    timer_iniciar(cron);
    TarjanStatus st = tarjan_executar(g, &r);
    double ms = timer_parar_ms(cron);
    size_t pico = mt_peak_bytes();
    timer_destruir(cron);
    if (st != TARJAN_OK) {
        fprintf(stderr, "erro: memória insuficiente para o Tarjan\n");
        goto fim;
    }

    printf("Pontes e vértices de articulação (%s, visão simetrizada)\n",
           graph_rep_name(graph_rep(g)));
    printf("  pontes: %zu\n", r.num_pontes);
    printf("  vértices de articulação: %zu\n", r.num_articulacoes);
    if (r.num_articulacoes)
        printf("  maior impacto (vértices isolados do maior pedaço sem ele):\n");
    for (size_t i = 0; i < r.num_articulacoes && i < 10; i++)
        printf("    %2zu. %llu: %zu vértices, em %zu pedaços\n", i + 1,
               idmap_original(&ids, r.articulacoes[i].v), r.articulacoes[i].impacto,
               r.articulacoes[i].pedacos);

    codigo = registrar(op, g, "articulacao", ms, pico, base) ? 0 : 1;
    if (!desenhar_articulacao(op, g, &ids, &r))
        codigo = 1;
    if (op->saida) {
        FILE *f = fopen(op->saida, "w");
        if (!f) {
            fprintf(stderr, "erro: não foi possível gravar '%s'\n", op->saida);
            codigo = 1;
        } else {
            fprintf(f, "vertice,impacto,pedacos\n");
            for (size_t i = 0; i < r.num_articulacoes; i++)
                fprintf(f, "%llu,%zu,%zu\n", idmap_original(&ids, r.articulacoes[i].v),
                        r.articulacoes[i].impacto, r.articulacoes[i].pedacos);
            fclose(f);
        }
    }
    tarjan_liberar(&r);
fim:
    graph_destroy(g);
    idmap_liberar(&ids);
    return codigo;
}

/*
 * --algo dijkstra (#66, #69): caminho de menor atrito a partir de --source.
 *
 * O grafo é o do modelo de custo (#65): cada "A segue B" vira a aresta B -> A,
 * no sentido em que a publicação anda, com peso 1 / (1 + contatos em comum).
 * --source é quem publica a campanha, e a distância de cada vértice é o atrito
 * acumulado até a publicação chegar a ele.
 *
 * Medição: o tempo é só o do Dijkstra. Na memória entram o grafo com peso e o
 * Dijkstra; as visões direcionada e simetrizada, que só servem para calcular
 * os custos, são liberadas antes da medição do algoritmo. O tempo de montar o
 * grafo com peso é mostrado à parte.
 */
static int executar_dijkstra(const EdgeList *el, const Opcoes *op)
{
    if (!op->tem_origem) {
        fprintf(stderr, "erro: --algo dijkstra precisa de --source <id>\n");
        return 1;
    }
    GraphRep rep = op->estrutura == ESTRUTURA_MATRIZ ? GRAPH_MATRIX : GRAPH_LIST;
    IdMap ids;
    idmap_iniciar(&ids);
    Graph *dir = NULL, *sim = NULL, *g = NULL;
    size_t base = mt_current_bytes();
    Timer *cron = timer_criar();
    if (!cron) {
        fprintf(stderr, "erro: memória insuficiente para o cronômetro\n");
        idmap_liberar(&ids);
        return 1;
    }

    int codigo = 1;
    timer_iniciar(cron);
    if (graph_build(el, &ids, rep, GRAPH_DIRECTED, &dir) != GRAPH_OK ||
        graph_build(el, &ids, rep, GRAPH_SYMMETRIC, &sim) != GRAPH_OK ||
        custo_construir(dir, sim, rep, CUSTO_SENTIDO_PROPAGACAO, &g, NULL) != CUSTO_OK) {
        fprintf(stderr, "erro: memória insuficiente para montar o grafo com peso como %s\n",
                graph_rep_name(rep));
        goto fim;
    }
    double ms_custo = timer_parar_ms(cron);
    graph_destroy(dir);
    graph_destroy(sim);
    dir = sim = NULL;

    size_t origem, destino = 0;
    if (!idmap_buscar(&ids, op->origem, &origem)) {
        fprintf(stderr, "erro: o vértice %llu não existe no grafo\n", op->origem);
        goto fim;
    }
    if (op->tem_destino && !idmap_buscar(&ids, op->destino, &destino)) {
        fprintf(stderr, "erro: o vértice %llu não existe no grafo\n", op->destino);
        goto fim;
    }

    DijkstraResultado r;
    mt_reset_peak();
    timer_iniciar(cron);
    DijkstraStatus st = dijkstra_executar(g, origem, &r);
    double ms = timer_parar_ms(cron);
    size_t pico = mt_peak_bytes();
    if (st != DIJKSTRA_OK) {
        fprintf(stderr, "erro: %s\n", st == DIJKSTRA_ERRO_MEMORIA
                                          ? "memória insuficiente para o Dijkstra"
                                          : "o Dijkstra não pôde rodar sobre este grafo");
        goto fim;
    }

    size_t n = graph_num_vertices(g);
    double soma = 0.0, maior = 0.0;
    size_t mais_longe = origem;
    for (size_t v = 0; v < n; v++)
        if (r.dist[v] != DIJKSTRA_INF) {
            soma += r.dist[v];
            if (r.dist[v] > maior) {
                maior = r.dist[v];
                mais_longe = v;
            }
        }
    printf("Dijkstra a partir de %llu (%s, grafo com peso no sentido da propagação)\n",
           op->origem, graph_rep_name(rep));
    printf("  peso: 1 / (1 + contatos em comum); grafo montado em %.3f ms\n", ms_custo);
    printf("  alcançados: %zu de %zu vértices (%.2f%%)\n", r.alcancados, n,
           100.0 * (double)r.alcancados / (double)n);
    printf("  atrito médio até os alcançados: %.6f\n",
           r.alcancados > 1 ? soma / (double)(r.alcancados - 1) : 0.0);
    printf("  maior atrito: %.6f (até %llu)\n", maior, idmap_original(&ids, mais_longe));

    size_t *caminho = NULL, tam = 0;
    if (op->tem_destino) {
        tam = dijkstra_caminho(&r, destino, NULL, 0);
        if (tam == 0) {
            printf("  caminho até %llu: inalcançável\n", op->destino);
        } else {
            caminho = mt_malloc(tam * sizeof *caminho);
            if (!caminho) {
                fprintf(stderr, "erro: memória insuficiente para o caminho\n");
                dijkstra_liberar(&r);
                goto fim;
            }
            dijkstra_caminho(&r, destino, caminho, tam);
            printf("  caminho até %llu: atrito %.6f, %zu repasse(s)\n    ", op->destino,
                   r.dist[destino], tam - 1);
            imprimir_vertices(&ids, caminho, tam, 20, " -> ");
            printf("\n");
        }
    }

    codigo = registrar(op, g, "dijkstra", ms, pico, base) ? 0 : 1;
    if (!desenhar_dijkstra(op, g, &ids, &r, caminho, tam))
        codigo = 1;
    if (op->saida) {
        FILE *f = fopen(op->saida, "w");
        if (!f) {
            fprintf(stderr, "erro: não foi possível gravar '%s'\n", op->saida);
            codigo = 1;
        } else {
            /* alcançados, com o atrito e o vértice anterior no caminho */
            fprintf(f, "vertice,atrito,anterior\n");
            for (size_t v = 0; v < n; v++) {
                if (r.dist[v] == DIJKSTRA_INF)
                    continue;
                fprintf(f, "%llu,%.9g,", idmap_original(&ids, v), r.dist[v]);
                if (r.pred[v] != DIJKSTRA_NENHUM)
                    fprintf(f, "%llu", idmap_original(&ids, r.pred[v]));
                fprintf(f, "\n");
            }
            fclose(f);
        }
    }
    mt_free(caminho);
    dijkstra_liberar(&r);
fim:
    timer_destruir(cron);
    graph_destroy(g);
    graph_destroy(dir);
    graph_destroy(sim);
    idmap_liberar(&ids);
    return codigo;
}

/* Código de saída quando a clique exata para pelo limite de tempo: a linha do
 * log é gravada, mas a bateria registra a configuração como inviável. */
#define CODIGO_LIMITE_DE_TEMPO 3

/*
 * --algo clique e --algo clique-gulosa (#67, #68, #69): Clique Máxima na
 * visão recíproca, exata (com --limite) ou pela heurística gulosa, partindo
 * de todos os vértices.
 */
static int executar_clique(const EdgeList *el, const Opcoes *op, int gulosa)
{
    IdMap ids;
    Graph *g;
    size_t base;
    if (!montar_grafo(el, op, GRAPH_RECIPROCAL, &ids, &g, &base))
        return 1;
    const char *nome = gulosa ? "clique-gulosa" : "clique";

    int codigo = 1;
    Timer *cron = timer_criar();
    if (!cron) {
        fprintf(stderr, "erro: memória insuficiente para o cronômetro\n");
        goto fim;
    }
    CliqueResultado r;
    timer_iniciar(cron);
    CliqueStatus st = gulosa ? clique_gulosa(g, 0, &r) : clique_exata(g, op->limite_ms, &r);
    double ms = timer_parar_ms(cron);
    size_t pico = mt_peak_bytes();
    timer_destruir(cron);
    if (st != CLIQUE_OK) {
        fprintf(stderr, "erro: memória insuficiente para a clique\n");
        goto fim;
    }

    printf("Clique Máxima %s (%s, visão recíproca)\n",
           gulosa ? "pela heurística gulosa" : "exata", graph_rep_name(graph_rep(g)));
    printf("  tamanho: %zu vértices\n", r.tam);
    printf("  nós visitados: %llu\n", r.nos);
    if (gulosa)
        printf("  resultado: uma clique válida, não necessariamente a máxima\n");
    else if (r.exato)
        printf("  resultado: máxima (a busca terminou)\n");
    else
        printf("  resultado: NÃO garantidamente máxima: a busca parou no limite de %.0f ms\n",
               op->limite_ms);
    printf("  vértices: ");
    imprimir_vertices(&ids, r.clique, r.tam, 30, ", ");
    printf("\n");

    codigo = registrar(op, g, nome, ms, pico, base) ? 0 : 1;
    char titulo[160];
    snprintf(titulo, sizeof titulo, "Clique %s: %zu vértices, em destaque",
             gulosa ? "gulosa" : (r.exato ? "máxima" : "encontrada até o limite de tempo"), r.tam);
    if (!desenhar_clique(op, g, &ids, &r, titulo))
        codigo = 1;
    if (op->saida) {
        FILE *f = fopen(op->saida, "w");
        if (!f) {
            fprintf(stderr, "erro: não foi possível gravar '%s'\n", op->saida);
            codigo = 1;
        } else {
            fprintf(f, "vertice\n");
            for (size_t i = 0; i < r.tam; i++)
                fprintf(f, "%llu\n", idmap_original(&ids, r.clique[i]));
            fclose(f);
        }
    }
    if (codigo == 0 && !gulosa && !r.exato)
        codigo = CODIGO_LIMITE_DE_TEMPO;
    clique_liberar(&r);
fim:
    graph_destroy(g);
    idmap_liberar(&ids);
    return codigo;
}

int main(int argc, char **argv)
{
    Opcoes op;
    char erro[256];
    CliStatus st = cli_ler(argc, argv, &op, erro, sizeof erro);
    if (st == CLI_AJUDA) {
        cli_uso(stdout, argv[0]);
        return 0;
    }
    if (st == CLI_ERRO) {
        fprintf(stderr, "erro: %s\n\n", erro);
        cli_uso(stderr, argv[0]);
        return 1;
    }

    EdgeList el;
    EdgeListStatus le = edgelist_ler(op.entrada, &el);
    if (le != EDGELIST_OK) {
        fprintf(stderr, "erro: %s '%s'\n",
                le == EDGELIST_ERRO_MEMORIA ? "memória insuficiente para ler"
                                            : "não foi possível ler",
                op.entrada);
        return 1;
    }

    size_t v;
    if (!contar_vertices(&el, &v)) {
        fprintf(stderr, "erro: memória insuficiente para mapear os vértices\n");
        edgelist_liberar(&el);
        return 1;
    }
    resumir(op.entrada, &el, v);

    int codigo = 0;
    if (op.pasta_amostras) {
        codigo = gerar_amostras(&el, &op);
    } else if (op.recorte) {
        codigo = gerar_recorte(&el, &op);
    } else if (op.algoritmo == ALGO_BFS) {
        codigo = executar_bfs(&el, &op);
    } else if (op.algoritmo == ALGO_SEPARACAO) {
        if (op.dot)
            fprintf(stderr, "aviso: --dot não é usado com --algo separacao\n");
        codigo = executar_separacao(&el, &op);
    } else if (op.algoritmo == ALGO_COMPONENTES) {
        codigo = executar_componentes(&el, &op);
    } else if (op.algoritmo == ALGO_DFS) {
        codigo = executar_dfs(&el, &op);
    } else if (op.algoritmo == ALGO_CICLOS) {
        codigo = executar_ciclos(&el, &op);
    } else if (op.algoritmo == ALGO_BIPARTIDO) {
        codigo = executar_bipartido(&el, &op);
    } else if (op.algoritmo == ALGO_ARTICULACAO) {
        codigo = executar_articulacao(&el, &op);
    } else if (op.algoritmo == ALGO_DIJKSTRA) {
        codigo = executar_dijkstra(&el, &op);
    } else if (op.algoritmo == ALGO_CLIQUE) {
        codigo = executar_clique(&el, &op, 0);
    } else if (op.algoritmo == ALGO_CLIQUE_GULOSA) {
        codigo = executar_clique(&el, &op, 1);
    } else if (op.algoritmo == ALGO_NENHUM && op.dot) {
        codigo = desenhar_grafo(&el, &op);
    } else if (op.algoritmo != ALGO_NENHUM) {
        fprintf(stderr, "o algoritmo '%s' ainda não foi implementado\n",
                cli_nome_algoritmo(op.algoritmo));
        codigo = 2;
    }

    edgelist_liberar(&el);
    return codigo;
}
