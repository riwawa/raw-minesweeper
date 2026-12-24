#ifndef CELL_H
#define CELL_H
#include <stdbool.h>

typedef struct {
	bool tem_mina; 	// tem minas?
	int minas_vizinhas;//quantas bombas existem nos 8 vizinhos
	bool revelada;// o jogador já abriu essa casa
	bool tem_bandeira;//jogador marcou essa bandeira?
}cell_t;

#endif
