#include "board.h"
#include "cell.h"
#include "../utils/arena.h"
#include "../utils/string.h"
#include "../utils/hashmap.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

bool board_init(board_t *b, arena_t *arena, int largura, int altura, int minas){
	if(!b || largura<=0 || altura<=0||minas<0||minas>=largura*altura) return false;
	b->largura = largura;
	b->altura = altura;
	b->total_minas = minas;
	b->casas_seguras_restantes = (altura*largura) - minas;
	size_t capacidade = largura*altura;
	b->celulas = arena_alloc(arena, sizeof(hashmap_t));

	if(!b->celulas) return false;
	if(hash_table_init(b->celulas, capacidade)!=0){
		return false;
	}

	for (int y = 0; y < altura; y++) {
		for (int x = 0; x<largura; x++) {
			cell_t *celula = arena_alloc(arena, sizeof(cell_t));
			if(!celula) return false;
			celula->tem_mina= false;
			celula->revelada= false;
			celula->tem_bandeira= false;
			celula->minas_vizinhas=0;
			if(!hash_table_insert(b->celulas, x, y, celula)) return false;
		}
	} 

	return true;
}

/*
 * dado uma posicao (x,y) e tabuleiro b, validar se existe uma celula 
 * valida nessa coordenada. se sim, retornar ficha da celula, se nao NULL
 */
cell_t *board_get_cell(const board_t *b, int x, int y){
	if (!b||x<0||y<0||x>=b->largura||y>=b->altura) return NULL;
	cell_t *celula = hashmap_get(b->celulas, x, y);

	return celula;
}
/*
 * garantir a distribuicao de total_minas em posicoes x e y aleatorias
 * sem ter duas bombas na mesma casa
 */
void board_place_mines(board_t *b){
	if(!b || b->total_minas<=0) return;
	int contador = 0;

	while(contador<b->total_minas) {
		int x= rand()%b->largura;
		int y= rand()%b->altura;
		cell_t *c = board_get_cell(b,x,y);
		if(c!= NULL && c->tem_mina == false) {
			contador+=1;
			c->tem_mina = true;
		}
	}

}

/*
 * percorrer o mapa e preencher o campo celula->minas_vizinhas de 0 a 8
 */
void board_calcular_vizinhos(board_t *b){
	if(!b) return;
	for (int y=0; y < b->altura; y++) {
		for(int x=0; x<b->largura;x++){
			cell_t *c= board_get_cell(b,x,y);
			if(c!=NULL&&c->tem_mina == false) {
				int cont=0;
				for (int dy=-1; dy<=1; dy++) {
					for (int dx=-1; dx <= 1; dx++) {
						if(dx==0&&dy==0) continue;
						cell_t *vizinho = board_get_cell(b, x+dx, y+dy); // calcula os vizinhos ao redor do (x,y)
															   if(vizinho!=NULL && vizinho->tem_mina==true) cont++;
					}
				}
				c->minas_vizinhas = cont;
			}

		}
	}
}

/*
 *desenhar grid no terminal
 */
void board_print(const board_t *b){
	if(!b) return;
	string_t buffer;
	string_p_init(&buffer, 512);
	
	string_append(&buffer, "    ");

	for(int x = 0; x<b->largura; x++) {
		char temp[16];
		snprintf(temp,sizeof(temp),"%2d ", x);
		string_append(&buffer, temp);
	}
	string_push_char(&buffer, '\n');
	
	string_append(&buffer, "    +");
	for(int x=0; x<b->largura;x++) {
		string_append(&buffer, "---");
	}
	string_push_char(&buffer, '\n');
	
	// desenhar mapa
	for (int y=0; y<b->altura; y++) {
		char temp[16];
		snprintf(temp,sizeof(temp), "%2d | ", y);
		string_append(&buffer, temp);

		for(int x=0; x<b->largura;x++) {
			cell_t *c = board_get_cell(b,x,y);
			// exibicao das celulas
			if(c->tem_bandeira) {
				string_append(&buffer, " ⚑ ");
			} else if(!c->revelada) {
                                string_append(&buffer, " . ");
			} else if (c->tem_mina) {
				string_append(&buffer, "💣 ");	
			} else if(c->minas_vizinhas >0) {
				char temp_num[16];
				snprintf(temp_num, sizeof(temp_num), " %d ", c->minas_vizinhas);
				string_append(&buffer, temp_num);
			}
			else {
				string_append(&buffer, "   ");
			}
		}
	string_push_char(&buffer, '\n');
	}
	printf("%s", buffer.data);
	string_p_destroy(&buffer);
}
/*
 * expansao das células reveladas
 */
static void board_flood_fill(board_t *b, int x, int y) {
	cell_t *c=board_get_cell(b,x,y);
	if(!c||c->revelada||c->tem_bandeira) return;
	c->revelada = true;
	b->casas_seguras_restantes -=1;
	if(c->minas_vizinhas==0){
		for (int dy=-1; dy<=1; dy++) {
			for(int dx=-1; dx<=1;dx++) {
				if(dx==0 && dy==0) continue;
				board_flood_fill(b,x+dx, y+dy);
			}
		}
	}
}

/*
 * clicar em coordenada
 */
int board_reveal_cell(board_t *b, int x, int y) {
	cell_t *c=board_get_cell(b,x,y);
	if(!c||c->revelada||c->tem_bandeira) return -1;

	if(c->tem_mina == true){
		c->revelada = true;
		return 1;
	} else {
		board_flood_fill(b,x,y);
	}
	return 0;
}
/*
 * muda o estado da bandeira
 */
void board_toggle_flag(board_t *b, int x, int y) {
	cell_t *c = board_get_cell(b,x,y);
	if(!c || c->revelada==true) return;

	c->tem_bandeira = !c->tem_bandeira;
}
/*
 * verificar vitoria do jogador
 * se tiver pelo menos uma celula sem mina E nao foi revelada;
 * continua jogo
 */
bool board_check_win(const board_t *b) {
	if(!b) return false;
	return b->casas_seguras_restantes ==0;
}
