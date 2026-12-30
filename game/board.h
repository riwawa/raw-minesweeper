#ifndef BOARD_H
#define BOARD_H

// gerenciador de mapa / terreno do jogo
#include "../utils/hashmap.h"
#include "../utils/arena.h"
#include "cell.h"
typedef struct {
	int largura;
	int altura;
	int total_minas;
	int casas_seguras_restantes;
	hashmap_t *celulas;
}board_t;

bool board_init(board_t *b,arena_t *arena, int largura, int altura, int minas);
cell_t *board_get_cell(const board_t *b, int x, int y);
void board_place_mines(board_t *b);
void board_calcular_vizinhos(board_t *b);
void board_print(const board_t *b);
int board_reveal_cell(board_t *b, int x, int y);
void board_toggle_flag(board_t *b, int x, int y);
bool board_check_win(const board_t *b);

#endif
