
#include "filesorter.h"
#include <stdio.h>

int main(void) {
    if (fase1_merge_sort("transacoes.csv", "dados_ordenados.txt", SORT_VALOR) == 0) {
        printf("Fase 1 concluida: dados_ordenados.txt\n");
    }

    if (fase2_external_merge_sort("transacoes.csv", "ordenado_externo_data.csv", 4, SORT_DATA) == 0) {
        printf("Fase 2 concluida: ordenado_externo_data.csv\n");
    }

    if (fase1_merge_sort("transacoes.csv", "ordenado_por_id.csv", SORT_ID) == 0 &&
        fase3_criar_indice("ordenado_por_id.csv", "index.txt") == 0) {
        printf("Fase 3 concluida: index.txt gerado.\n");

        Transacao encontrada;
        const char *alvo = "TX1010";
        if (fase3_busca_binaria("ordenado_por_id.csv", "index.txt", alvo, &encontrada) == 1) {
            printf("Busca [%s]: %s | Cliente: %s | Valor: %.2f | Data: %s\n",
                   alvo, encontrada.id, encontrada.cliente, encontrada.valor, encontrada.data);
        } else {
            printf("Busca [%s]: nao encontrado.\n", alvo);
        }
    }

    return 0;
}