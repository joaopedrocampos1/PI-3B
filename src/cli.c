#include "cli.h"
#include "logger.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static const char *NOMES_ALGORITMO[] = {
    [ALGO_NENHUM] = "",
    [ALGO_BFS] = "bfs",
    [ALGO_DFS] = "dfs",
    [ALGO_COMPONENTES] = "componentes",
    [ALGO_CICLOS] = "ciclos",
    [ALGO_BIPARTIDO] = "bipartido",
    [ALGO_ARTICULACAO] = "articulacao",
    [ALGO_SEPARACAO] = "separacao",
    [ALGO_DIJKSTRA] = "dijkstra",
    [ALGO_CLIQUE] = "clique",
    [ALGO_CLIQUE_GULOSA] = "clique-gulosa",
};
#define NUM_ALGORITMOS (sizeof NOMES_ALGORITMO / sizeof NOMES_ALGORITMO[0])

typedef enum { OP_INPUT, OP_STRUCT, OP_ALGO, OP_SOURCE, OP_OUTPUT, OP_AMOSTRAR, OP_SEMENTE_RNG,
               OP_EXECUCAO, OP_LOG, OP_DOT, OP_RECORTE, OP_TARGET, OP_LIMITE } Opcao;

static const struct {
    const char *nome;
    Opcao id;
} OPCOES[] = {
    {"input", OP_INPUT},   {"struct", OP_STRUCT},     {"algo", OP_ALGO},
    {"source", OP_SOURCE}, {"output", OP_OUTPUT},     {"amostrar", OP_AMOSTRAR},
    {"semente-rng", OP_SEMENTE_RNG}, {"execucao", OP_EXECUCAO}, {"log", OP_LOG},
    {"dot", OP_DOT},       {"recorte", OP_RECORTE},       {"target", OP_TARGET},
    {"limite", OP_LIMITE},
};
#define NUM_OPCOES (sizeof OPCOES / sizeof OPCOES[0])

static CliStatus falhar(char *erro, size_t tam, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(erro, tam, fmt, ap);
    va_end(ap);
    return CLI_ERRO;
}

/* Inteiro não negativo, só dígitos, sem estourar unsigned long long
 * (mesma regra do leitor de arestas). */
static int ler_numero(const char *s, unsigned long long *valor)
{
    if (!isdigit((unsigned char)*s))
        return 0;
    char *fim;
    errno = 0;
    *valor = strtoull(s, &fim, 10);
    return errno != ERANGE && *fim == '\0';
}

static CliStatus aplicar(Opcoes *op, Opcao id, const char *valor, char *erro, size_t tam)
{
    switch (id) {
    case OP_INPUT:
        op->entrada = valor;
        break;
    case OP_OUTPUT:
        op->saida = valor;
        break;
    case OP_AMOSTRAR:
        op->pasta_amostras = valor;
        break;
    case OP_LOG:
        op->log = valor;
        break;
    case OP_DOT:
        op->dot = valor;
        break;
    case OP_STRUCT:
        if (strcmp(valor, "lista") == 0)
            op->estrutura = ESTRUTURA_LISTA;
        else if (strcmp(valor, "matriz") == 0)
            op->estrutura = ESTRUTURA_MATRIZ;
        else
            return falhar(erro, tam, "--struct aceita 'lista' ou 'matriz', não '%s'", valor);
        break;
    case OP_ALGO:
        for (size_t a = ALGO_NENHUM + 1; a < NUM_ALGORITMOS; a++)
            if (strcmp(valor, NOMES_ALGORITMO[a]) == 0) {
                op->algoritmo = (Algoritmo)a;
                return CLI_OK;
            }
        return falhar(erro, tam, "algoritmo desconhecido: '%s'", valor);
    case OP_SOURCE:
        if (!ler_numero(valor, &op->origem))
            return falhar(erro, tam, "--source precisa ser um ID inteiro não negativo, não '%s'", valor);
        op->tem_origem = 1;
        break;
    case OP_TARGET:
        if (!ler_numero(valor, &op->destino))
            return falhar(erro, tam, "--target precisa ser um ID inteiro não negativo, não '%s'", valor);
        op->tem_destino = 1;
        break;
    case OP_LIMITE: {
        unsigned long long ms;
        if (!ler_numero(valor, &ms) || ms > 86400000ULL)
            return falhar(erro, tam,
                          "--limite precisa ser um inteiro de 0 a 86400000 (ms), não '%s'", valor);
        op->limite_ms = (double)ms;
        break;
    }
    case OP_SEMENTE_RNG:
        if (!ler_numero(valor, &op->semente_rng))
            return falhar(erro, tam, "--semente-rng precisa ser um inteiro não negativo, não '%s'",
                          valor);
        break;
    case OP_RECORTE: {
        unsigned long long n;
        if (!ler_numero(valor, &n) || n == 0 || n > SIZE_MAX)
            return falhar(erro, tam, "--recorte precisa ser um inteiro positivo, não '%s'", valor);
        op->recorte = (size_t)n;
        break;
    }
    case OP_EXECUCAO: {
        unsigned long long n;
        if (!ler_numero(valor, &n) || n == 0 || n > UINT_MAX)
            return falhar(erro, tam, "--execucao precisa ser um inteiro positivo, não '%s'", valor);
        op->execucao = (unsigned)n;
        break;
    }
    }
    return CLI_OK;
}

CliStatus cli_ler(int argc, char **argv, Opcoes *op, char *erro, size_t tam_erro)
{
    memset(op, 0, sizeof *op);
    op->estrutura = ESTRUTURA_LISTA;
    op->algoritmo = ALGO_NENHUM;
    op->semente_rng = CLI_SEMENTE_RNG_PADRAO;
    op->execucao = 1;
    op->log = LOG_CAMINHO_PADRAO;
    op->limite_ms = CLI_LIMITE_PADRAO_MS;

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (strcmp(arg, "--help") == 0 || strcmp(arg, "-h") == 0)
            return CLI_AJUDA;
        if (strncmp(arg, "--", 2) != 0)
            return falhar(erro, tam_erro, "argumento inesperado: '%s'", arg);

        /* "--nome=valor" ou "--nome valor" */
        const char *nome = arg + 2;
        const char *igual = strchr(nome, '=');
        size_t tam_nome = igual ? (size_t)(igual - nome) : strlen(nome);

        size_t k = 0;
        while (k < NUM_OPCOES &&
               !(strlen(OPCOES[k].nome) == tam_nome && strncmp(OPCOES[k].nome, nome, tam_nome) == 0))
            k++;
        if (k == NUM_OPCOES)
            return falhar(erro, tam_erro, "opção desconhecida: '%.*s'", (int)(tam_nome + 2), arg);

        const char *valor = igual ? igual + 1 : (i + 1 < argc ? argv[++i] : NULL);
        /* "--input --struct lista": --struct é outra opção, não um nome de arquivo */
        if (!valor || *valor == '\0' || (!igual && strncmp(valor, "--", 2) == 0))
            return falhar(erro, tam_erro, "--%s precisa de um valor", OPCOES[k].nome);

        CliStatus st = aplicar(op, OPCOES[k].id, valor, erro, tam_erro);
        if (st != CLI_OK)
            return st;
    }

    if (!op->entrada)
        return falhar(erro, tam_erro, "falta o arquivo de entrada: --input <arquivo>");
    if (op->pasta_amostras && op->algoritmo != ALGO_NENHUM)
        return falhar(erro, tam_erro, "--amostrar não pode ser usado junto com --algo");
    if (op->pasta_amostras && op->dot)
        return falhar(erro, tam_erro, "--dot não pode ser usado junto com --amostrar");
    if (op->tem_destino && op->algoritmo != ALGO_DIJKSTRA)
        return falhar(erro, tam_erro, "--target só é usado com --algo dijkstra");
    if (op->recorte) {
        if (op->algoritmo != ALGO_NENHUM || op->pasta_amostras || op->dot)
            return falhar(erro, tam_erro,
                          "--recorte não pode ser usado junto com --algo, --amostrar ou --dot");
        if (!op->tem_origem || !op->saida)
            return falhar(erro, tam_erro,
                          "--recorte precisa de --source (a semente) e de --output (o arquivo)");
    }
    return CLI_OK;
}

void cli_uso(FILE *f, const char *programa)
{
    fprintf(f,
            "uso: %s --input <arquivo> [opções]\n"
            "\n"
            "  --input <arquivo>      edge list (uma aresta \"origem destino\" por linha)\n"
            "  --struct lista|matriz  representação do grafo (padrão: lista)\n"
            "  --algo <nome>          bfs, dfs, componentes, ciclos, bipartido, articulacao,\n"
            "                         separacao, dijkstra, clique, clique-gulosa\n"
            "  --source <id>          vértice de origem, para os algoritmos que usam um\n"
            "                         (no dijkstra, quem publica a campanha)\n"
            "  --target <id>          destino do dijkstra: mostra o caminho até ele (opcional)\n"
            "  --limite <ms>          tempo máximo da clique exata; 0 desliga (padrão: %.0f)\n"
            "  --output <arquivo>     arquivo de saída dos resultados; em separacao, prefixo\n"
            "                         dos CSVs (<prefixo>_histograma.csv e _perfis.csv)\n"
            "  --amostrar <pasta>     grava as amostras por BFS (3 sementes x N = 100, 250,\n"
            "                         500 e 1.000) em <pasta>\n"
            "  --recorte <N>          grava em --output o subgrafo induzido pelos N primeiros\n"
            "                         vértices de um BFS sem sentido a partir de --source\n"
            "  --semente-rng <n>      semente dos sorteios: amostras e perfis da separacao\n"
            "                         (padrão: %llu)\n"
            "  --execucao <n>         número desta execução, gravado no log; a 1 é o\n"
            "                         aquecimento do protocolo (padrão: 1)\n"
            "  --log <arquivo>        CSV onde cada execução de --algo acrescenta uma linha\n"
            "                         com tempo e memória (padrão: %s)\n"
            "  --dot <arquivo>        grava o grafo em formato Graphviz, com o resultado de\n"
            "                         --algo destacado (legível só em grafos pequenos)\n"
            "  --help                 mostra esta ajuda\n"
            "\n"
            "Toda opção aceita também a forma --opcao=valor.\n"
            "Sem --algo, --amostrar nem --recorte, só lê o arquivo e mostra um resumo.\n"
            "\n"
            "exemplos:\n"
            "  %s --input data/recorte_n10000.txt\n"
            "  %s --input data/recorte_n10000.txt --algo componentes --struct matriz\n",
            programa, CLI_LIMITE_PADRAO_MS, CLI_SEMENTE_RNG_PADRAO, LOG_CAMINHO_PADRAO, programa,
            programa);
}

const char *cli_nome_algoritmo(Algoritmo a)
{
    return (size_t)a < NUM_ALGORITMOS ? NOMES_ALGORITMO[a] : "";
}
