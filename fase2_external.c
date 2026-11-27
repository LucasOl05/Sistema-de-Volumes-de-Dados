#include "filesorter.h"
#include <stdlib.h>
#include <string.h>

static CampoOrdenacao g_campo_qsort = SORT_VALOR;

static int qsort_cmp(const void *pa, const void *pb) {
    const Transacao *a = (const Transacao *)pa;
    const Transacao *b = (const Transacao *)pb;
    return comparar_transacoes(a, b, g_campo_qsort);
}

static void nome_temp(char *buf, size_t tam, int idx) {
    snprintf(buf, tam, "temp%d.txt", idx);
}

int fase2_external_merge_sort(const char *entrada, const char *saida, size_t max_registros_bloco, CampoOrdenacao campo) {
    FILE *in = fopen(entrada, "r");
    if (!in) {
        perror("Erro ao abrir arquivo grande");
        return -1;
    }

    if (max_registros_bloco == 0) max_registros_bloco = 1;

    Transacao *bloco = malloc(max_registros_bloco * sizeof(Transacao));
    if (!bloco) {
        fclose(in);
        return -1;
    }

    char linha[MAX_LINE];
    int primeira = 1;
    char cabecalho[MAX_LINE] = "ID_Transacao,ID_Cliente,Valor,Data";
    int num_temps = 0;

    while (1) {
        size_t qtd = 0;
        while (qtd < max_registros_bloco && fgets(linha, MAX_LINE, in)) {
            if (primeira) {
                primeira = 0;
                if (strncmp(linha, "ID_Transacao,", 13) == 0) {
                    strncpy(cabecalho, linha, MAX_LINE - 1);
                    cabecalho[strcspn(cabecalho, "\r\n")] = '\0';
                    continue;
                }
            }
            Transacao t;
            if (parse_linha(linha, &t)) {
                bloco[qtd++] = t;
            }
        }

        if (qtd == 0) break;

        g_campo_qsort = campo;
        qsort(bloco, qtd, sizeof(Transacao), qsort_cmp);

        num_temps++;
        char nome_arq[64];
        nome_temp(nome_arq, sizeof(nome_arq), num_temps);

        FILE *tf = fopen(nome_arq, "w");
        if (!tf) {
            perror("Erro ao criar arquivo temporario");
            free(bloco);
            fclose(in);
            return -1;
        }
        for (size_t i = 0; i < qtd; i++) {
            escrever_transacao(tf, &bloco[i]);
        }
        fclose(tf);
    }

    free(bloco);
    fclose(in);

    FILE *out = fopen(saida, "w");
    if (!out) {
        perror("Erro ao criar arquivo final ordenado");
        return -1;
    }
    fprintf(out, "%s\n", cabecalho);

    if (num_temps == 0) {
        fclose(out);
        return 0;
    }

    FILE **fps = calloc((size_t)num_temps, sizeof(FILE *));
    Transacao *atuais = calloc((size_t)num_temps, sizeof(Transacao));
    int *ativos = calloc((size_t)num_temps, sizeof(int));

    for (int i = 0; i < num_temps; i++) {
        char nome_arq[64];
        nome_temp(nome_arq, sizeof(nome_arq), i + 1);
        fps[i] = fopen(nome_arq, "r");
        if (fps[i] && fgets(linha, MAX_LINE, fps[i]) && parse_linha(linha, &atuais[i])) {
            ativos[i] = 1;
        }
    }

    while (1) {
        int menor_idx = -1;
        for (int i = 0; i < num_temps; i++) {
            if (!ativos[i]) continue;
            if (menor_idx == -1 || comparar_transacoes(&atuais[i], &atuais[menor_idx], campo) < 0) {
                menor_idx = i;
            }
        }

        if (menor_idx == -1) break;

        escrever_transacao(out, &atuais[menor_idx]);

        if (fps[menor_idx] && fgets(linha, MAX_LINE, fps[menor_idx]) && parse_linha(linha, &atuais[menor_idx])) {
            ativos[menor_idx] = 1;
        } else {
            ativos[menor_idx] = 0;
        }
    }

    for (int i = 0; i < num_temps; i++) {
        if (fps[i]) fclose(fps[i]);
        char nome_arq[64];
        nome_temp(nome_arq, sizeof(nome_arq), i + 1);
        remove(nome_arq);
    }

    free(fps);
    free(atuais);
    free(ativos);
    fclose(out);
    return 0;
}