#ifndef CLI_H
#define CLI_H

#include <stddef.h>
#include <stdio.h>

/*
 * Leitura dos argumentos de linha de comando.
 *
 * Toda opção aceita as formas "--opcao valor" e "--opcao=valor". Se uma
 * opção se repete, vale a última.
 */

typedef enum {
    ESTRUTURA_LISTA,
    ESTRUTURA_MATRIZ
} Estrutura;

typedef enum {
    ALGO_NENHUM,
    ALGO_BFS,
    ALGO_DFS,
    ALGO_COMPONENTES,
    ALGO_CICLOS,
    ALGO_BIPARTIDO,
    ALGO_ARTICULACAO,
    ALGO_SEPARACAO,     /* graus de separação perfil comum -> influenciador (#17) */
    ALGO_DIJKSTRA,      /* caminho de menor atrito (#66, #69) */
    ALGO_CLIQUE,        /* Clique Máxima exata (#67, #69) */
    ALGO_CLIQUE_GULOSA  /* heurística gulosa da Clique Máxima (#68, #69) */
} Algoritmo;

typedef struct {
    const char *entrada;              /* --input (obrigatório) */
    Estrutura estrutura;              /* --struct lista|matriz; padrão: lista */
    Algoritmo algoritmo;              /* --algo; padrão: nenhum */
    int tem_origem;                   /* --source foi informado? */
    unsigned long long origem;        /* --source: ID original do vértice */
    const char *saida;                /* --output; NULL se ausente */
    const char *pasta_amostras;       /* --amostrar: pasta onde gravar as amostras */
    size_t recorte;                   /* --recorte: N vértices do recorte; 0 se ausente */
    unsigned long long semente_rng;   /* --semente-rng; padrão: CLI_SEMENTE_RNG_PADRAO */
    unsigned execucao;                /* --execucao: número desta execução no log; padrão: 1 */
    const char *log;                  /* --log: CSV das medições; padrão: LOG_CAMINHO_PADRAO */
    const char *dot;                  /* --dot: arquivo .dot com o grafo e o resultado; NULL se ausente */
    int tem_destino;                  /* --target foi informado? */
    unsigned long long destino;       /* --target: ID original do destino (dijkstra) */
    double limite_ms;                 /* --limite: tempo máximo da clique exata, em ms;
                                         0 desliga; padrão: CLI_LIMITE_PADRAO_MS */
} Opcoes;

#define CLI_SEMENTE_RNG_PADRAO 2026ULL
#define CLI_LIMITE_PADRAO_MS   60000.0   /* 1 minuto */

typedef enum {
    CLI_OK,
    CLI_AJUDA,   /* pediu --help */
    CLI_ERRO     /* argumentos inválidos; a mensagem vai para `erro` */
} CliStatus;

/* Preenche `op` a partir de argv. Em CLI_ERRO, escreve em `erro` (até
 * `tam_erro` bytes) uma mensagem para o usuário. */
CliStatus cli_ler(int argc, char **argv, Opcoes *op, char *erro, size_t tam_erro);

/* Texto de uso, com todas as opções. */
void cli_uso(FILE *f, const char *programa);

/* Nome do algoritmo como escrito na linha de comando ("bfs", ...). */
const char *cli_nome_algoritmo(Algoritmo a);

#endif
