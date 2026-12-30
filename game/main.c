#include <stdio.h>
#include <stdbool.h>
#include "../utils/arena.h"
#include "board.h"
#include <stdlib.h>
#include <time.h>

int main(void) {
	// 1\. SELEÇÃO DE NÍVEL / DIFICULDADE 
	printf("=================================\n"); 
	printf(" meu campo minado ! \n"); 
	printf("=================================\n");
	printf("Escolha o nivel de dificuldade:\n"); 
	printf("1. Facil (9x9 - 10 minas)\n"); 
	printf("2. Medio (16x16 - 40 minas)\n"); 
	printf("3. Dificil (30x16 - 99 minas)\n"); 
	printf("4. Personalizado (voce escolhe)\n"); 
	printf("Opcao: ");
	int opcao;
	if(scanf("%d", &opcao)!=1){printf("opcao invalida! encerrando...");return 1;}
	
	// SETUP
	int largura = 9, altura=9, minas=10;

	if(opcao==2) {
		largura=16;
		altura=16;
		minas=40;
	} else if(opcao == 3) {
		largura=30;
		altura=16;
		minas=99;
	} else if (opcao==4) {
		printf("Digite a largura, altura e quantidade de minas (ex. 10 15 15): ");
		if(scanf("%d %d %d", &largura, &altura, &minas) !=3|| largura<=0 || altura<=0) {
			printf("valores invalidos! encerando..");return 1;
		} 
	}
	srand((unsigned int)time(NULL));
	arena_t *arena = arena_init(2*1024*1024); //2mb
	if(arena==NULL) {
		fprintf(stderr, "rawmine: sem memoria\n");
		return 1;
	}	
	board_t b;
	if(!board_init(&b, arena, largura, altura, minas)) {
		printf("ERRO: falha ao inicializar o tabuleiro na memória");
		arena_destroy(arena);
		return 1;
	}
	board_place_mines(&b);
	board_calcular_vizinhos(&b);

	// loop
	bool jogo_rodando = true;

	while(jogo_rodando){
		printf("\n=================================\n");
		board_print(&b);
		printf("Casas seguras restantes: %d\n", b.casas_seguras_restantes);
		printf("=================================\n");

		printf("Comando ('r x y' para revelar ou 'f x y' para bandeira): "); 
		char acao; 
		int x, y;
		int n = scanf(" %c %d %d", &acao, &x, &y);
		if(n==EOF) break;
		if(n!=3) {
			printf("Entrada invalida! Tente novamente.\n");
			continue;
		}
		if(acao=='r' || acao == 'R'){
			int resultado =  board_reveal_cell(&b,x,y);
			if(resultado==1) {
				printf("\n●～*BOOM! VOCE PISOU EM UMA MINA! GAME OVER ●～*\n");
				jogo_rodando=false;
			} else if (resultado==-1){
				printf("\n⚠️  jogada invalida.\n");
			} else {
				if(board_check_win(&b)) {
					printf("\n ◝(ᵔᗜᵔ)◜ PARABÉNS! Você venceu.\n ");
					jogo_rodando=false;
				}
			}
		} else if (acao== 'f' || acao == 'F') {
			board_toggle_flag(&b,x,y);
		} else {
			printf("\nComando desconhecido! use 'r' ou 'f'.\n");
		}

	}

	printf("\n--TABULEIRO FINAL--\n");
	board_print(&b);
	arena_destroy(arena);
	return 0;
}
