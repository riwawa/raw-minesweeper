#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "../utils/arena.h"
#include "board.h"
#include "cell.h"

int main(void) {
    // 1. Garante que cada execução tenha bombas em posições diferentes
    srand((unsigned int)time(NULL));

    // 2. Cria a sua Arena de memória (ex: 1 MB)
    arena_t *arena = arena_init(1024 * 1024);
    if(!arena) {
	printf("Erro ao alocar a arena!\n");
	return 1;
    }
    // 3. Cria e inicializa um tabuleiro 8x8 com 10 minas
    board_t b;
    if (!board_init(&b, arena, 8, 8, 10)) {
        printf("❌ Erro ao inicializar o tabuleiro!\n");
        return 1;
    }

    // 4. Sorteia as bombas e calcula a contagem de vizinhos
    board_place_mines(&b);
    board_calcular_vizinhos(&b);

    // 5. Teste 1: Imprime o mapa fechado (Visão do Jogador)
    printf("=== 1. TABULEIRO INICIAL (VISÃO DO JOGADOR) ===\n\n");
    board_print(&b);

    // 6. Teste 2: Revela todas as casas para validar os cálculos
    printf("\n=== 2. MODO DEBUG (REVELANDO O MAPA INTEIRO) ===\n\n");
    for (int y = 0; y < b.altura; y++) {
        for (int x = 0; x < b.largura; x++) {
            cell_t *c = board_get_cell(&b, x, y);
            if (c) {
                c->revelada = true; // Força a revelação
            }
        }
    }
    board_print(&b);

    printf("\n✅ Teste do tabuleiro concluído com sucesso!\n");
    return 0;
}


