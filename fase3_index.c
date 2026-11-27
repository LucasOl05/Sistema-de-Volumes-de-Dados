#include "filesorter.h"
#include <stdlib.h>
#include <string.h>

int fase3_criar_indice(const char *arquivo_ordenado_por_id, const char *arquivo_indice) {
    FILE *in = fopen(arquivo_ordenado_por_id, "r");
    if (!in) {
        perror("Erro ao abrir arquivo ordenado por ID");
        return -1;
    }

    FILE *idx = fopen(arquivo_indice, "w");
    if (!idx) {
        perror("Erro ao criar index.txt");
        fclose(in);
        return -1;
    }

    char linha[MAX_LINE];
    int primeira = 1;

    while (1) {
        long pos_byte = ftell(in);
        if (!fgets(linha, MAX_LINE, in)) break;

        if (primeira) {
            primeira = 0;
            if (strncmp(linha, "ID_Transacao,", 13) == 0) {
                continue;
            }
        }

        Transacao t;
        if (parse_linha(linha, &t)) {
            fprintf(idx, "%s,%ld\n", t.id, pos_byte);
        }
    }

    fclose(idx);
    fclose(in);
    return 0;
}

int fase3_busca_binaria(const char *arquivo_dados, const char *arquivo_indice, const char *id_alvo, Transacao *resultado) {
    FILE *idx = fopen(arquivo_indice, "r");
    if (!idx) {
        perror("Erro ao abrir index.txt");
        return -1;
    }

    size_t cap = 64, n = 0;
    IndiceEntry *entradas = malloc(cap * sizeof(IndiceEntry));
    if (!entradas) {
        fclose(idx);
        return -1;
    }

    char linha[MAX_LINE];
    while (fgets(linha, MAX_LINE, idx)) {
        linha[strcspn(linha, "\r\n")] = '\0';
        if (linha[0] == '\0') continue;

        char *virgula = strchr(linha, ',');
        if (!virgula) continue;
        *virgula = '\0';

        if (n == cap) {
            cap *= 2;
            IndiceEntry *novo = realloc(entradas, cap * sizeof(IndiceEntry));
            if (!novo) {
                free(entradas);
                fclose(idx);
                return -1;
            }
            entradas = novo;
        }

        strncpy(entradas[n].id, linha, MAX_ID - 1);
        entradas[n].id[MAX_ID - 1] = '\0';
        entradas[n].offset = atol(virgula + 1);
        n++;
    }
    fclose(idx);

    int esq = 0, dir = (int)n - 1;
    long offset_encontrado = -1;

    while (esq <= dir) {
        int meio = esq + (dir - esq) / 2;
        int cmp = strcmp(entradas[meio].id, id_alvo);
        if (cmp == 0) {
            offset_encontrado = entradas[meio].offset;
            break;
        } else if (cmp < 0) {
            esq = meio + 1;
        } else {
            dir = meio - 1;
        }
    }

    free(entradas);

    if (offset_encontrado < 0) {
        return 0;
    }

    FILE *dados = fopen(arquivo_dados, "r");
    if (!dados) {
        perror("Erro ao abrir arquivo de dados");
        return -1;
    }

    if (fseek(dados, offset_encontrado, SEEK_SET) != 0) {
        perror("Erro no fseek");
        fclose(dados);
        return -1;
    }

    char registro[MAX_LINE];
    int achou = 0;
    if (fgets(registro, MAX_LINE, dados) && parse_linha(registro, resultado)) {
        achou = 1;
    }

    fclose(dados);
    return achou;
}