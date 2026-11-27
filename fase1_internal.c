#include "filesorter.h"
#include <stdlib.h>
#include <string.h>

int parse_linha(const char *linha, Transacao *t) {
    char copia[MAX_LINE];
    strncpy(copia, linha, MAX_LINE - 1);
    copia[MAX_LINE - 1] = '\0';
    copia[strcspn(copia, "\r\n")] = '\0';

    if (copia[0] == '\0') return 0;

    char *p1 = strtok(copia, ",");
    char *p2 = strtok(NULL, ",");
    char *p3 = strtok(NULL, ",");
    char *p4 = strtok(NULL, ",");

    if (!p1 || !p2 || !p3 || !p4) return 0;

    strncpy(t->id, p1, MAX_ID - 1);
    t->id[MAX_ID - 1] = '\0';

    strncpy(t->cliente, p2, MAX_ID - 1);
    t->cliente[MAX_ID - 1] = '\0';

    t->valor = atof(p3);

    strncpy(t->data, p4, MAX_DATE - 1);
    t->data[MAX_DATE - 1] = '\0';

    return 1;
}

int comparar_transacoes(const Transacao *a, const Transacao *b, CampoOrdenacao campo) {
    if (campo == SORT_VALOR) {
        if (a->valor < b->valor) return -1;
        if (a->valor > b->valor) return 1;
        return strcmp(a->id, b->id);
    } else if (campo == SORT_DATA) {
        int cmp = strcmp(a->data, b->data);
        if (cmp != 0) return cmp;
        return strcmp(a->id, b->id);
    } else {
        return strcmp(a->id, b->id);
    }
}

void escrever_transacao(FILE *fp, const Transacao *t) {
    fprintf(fp, "%s,%s,%.2f,%s\n", t->id, t->cliente, t->valor, t->data);
}

static void merge_arrays(Transacao *arr, Transacao *temp, int left, int mid, int right, CampoOrdenacao campo) {
    int i = left, j = mid + 1, k = left;

    while (i <= mid && j <= right) {
        if (comparar_transacoes(&arr[i], &arr[j], campo) <= 0) {
            temp[k++] = arr[i++];
        } else {
            temp[k++] = arr[j++];
        }
    }
    while (i <= mid) temp[k++] = arr[i++];
    while (j <= right) temp[k++] = arr[j++];

    for (i = left; i <= right; i++) {
        arr[i] = temp[i];
    }
}

static void merge_sort_rec(Transacao *arr, Transacao *temp, int left, int right, CampoOrdenacao campo) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    merge_sort_rec(arr, temp, left, mid, campo);
    merge_sort_rec(arr, temp, mid + 1, right, campo);
    merge_arrays(arr, temp, left, mid, right, campo);
}

int fase1_merge_sort(const char *entrada, const char *saida, CampoOrdenacao campo) {
    FILE *in = fopen(entrada, "r");
    if (!in) {
        perror("Erro ao abrir arquivo de entrada");
        return -1;
    }

    size_t cap = 64, n = 0;
    Transacao *arr = malloc(cap * sizeof(Transacao));
    if (!arr) {
        fclose(in);
        return -1;
    }

    char linha[MAX_LINE];
    int primeira = 1;
    char cabecalho[MAX_LINE] = "ID_Transacao,ID_Cliente,Valor,Data";

    while (fgets(linha, MAX_LINE, in)) {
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
            if (n == cap) {
                cap *= 2;
                Transacao *novo = realloc(arr, cap * sizeof(Transacao));
                if (!novo) {
                    free(arr);
                    fclose(in);
                    return -1;
                }
                arr = novo;
            }
            arr[n++] = t;
        }
    }
    fclose(in);

    if (n > 1) {
        Transacao *temp = malloc(n * sizeof(Transacao));
        if (!temp) {
            free(arr);
            return -1;
        }
        merge_sort_rec(arr, temp, 0, (int)n - 1, campo);
        free(temp);
    }

    FILE *out = fopen(saida, "w");
    if (!out) {
        perror("Erro ao criar arquivo de saida");
        free(arr);
        return -1;
    }

    fprintf(out, "%s\n", cabecalho);
    for (size_t i = 0; i < n; i++) {
        escrever_transacao(out, &arr[i]);
    }

    fclose(out);
    free(arr);
    return 0;
}