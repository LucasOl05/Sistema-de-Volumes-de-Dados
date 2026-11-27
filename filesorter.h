#ifndef FILESORTER_H
#define FILESORTER_H

#include <stddef.h>
#include <stdio.h>

#define MAX_LINE 256
#define MAX_ID 32
#define MAX_DATE 32

typedef struct {
    char id[MAX_ID];
    char cliente[MAX_ID];
    double valor;
    char data[MAX_DATE];
} Transacao;

typedef struct {
    char id[MAX_ID];
    long offset;
} IndiceEntry;

typedef enum {
    SORT_VALOR = 1,
    SORT_DATA = 2,
    SORT_ID = 3
} CampoOrdenacao;

int parse_linha(const char *linha, Transacao *t);
int comparar_transacoes(const Transacao *a, const Transacao *b, CampoOrdenacao campo);
void escrever_transacao(FILE *fp, const Transacao *t);

int fase1_merge_sort(const char *entrada, const char *saida, CampoOrdenacao campo);
int fase2_external_merge_sort(const char *entrada, const char *saida, size_t max_registros_bloco, CampoOrdenacao campo);
int fase3_criar_indice(const char *arquivo_ordenado_por_id, const char *arquivo_indice);
int fase3_busca_binaria(const char *arquivo_dados, const char *arquivo_indice, const char *id_alvo, Transacao *resultado);

#endif