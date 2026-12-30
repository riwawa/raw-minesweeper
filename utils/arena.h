#pragma once

#include <stddef.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stddef.h>
/*
 * alocador de arena solicita um grande bloco de memória direto
 * do sistema operacional
 */
typedef enum{
	arena_error_ok=0,
	arena_error_alloc,
} arena_error_t;
typedef struct {
	unsigned char *reserva;	 	 // comeco da reserva
	size_t capacidade;		 // tamanho total
	size_t len;			 // qtd. de  bytes ja entregue
	unsigned char *bump_pointer;     // ponteiro de avanco	
	arena_error_t error;
}arena_t;

// 1. reserva espaco do endereco virtual

// inicializa uma arena já existente
static inline int arena_p_init(arena_t *arena, size_t r){
	arena->capacidade = r;
	arena->reserva=malloc(r);
	if(arena->reserva == NULL){
		arena->error = arena_error_alloc;
		return 1;
	}
	arena->len = 0;
	arena->bump_pointer = arena->reserva;
	arena->error = arena_error_ok;
	return 0;
}
// aloca a struct no heap e chama p_init
static inline arena_t *arena_init(size_t capacidade){
	arena_t *arena = malloc(sizeof(arena_t));
	if(arena==NULL) return NULL;
	if(arena_p_init(arena,capacidade)!=0) {
		free(arena);
		return NULL;
	}
	return arena;
}

// 2. alocacao do espaco já reservado	
static inline void* arena_alloc(arena_t *arena, size_t req_len){
	size_t a = _Alignof(max_align_t);
	size_t inicio = (arena->len+a-1) & ~(a-1);

	if(inicio>arena->capacidade || req_len>arena->capacidade-inicio) {
		arena->error=arena_error_alloc;
		return NULL;
	}
	arena->len=inicio+req_len;
	arena->bump_pointer=arena->reserva+arena->len;
	return arena->reserva+inicio;
}
// reset e destroy
// limpeza para reuso; descartar os allocs
static inline void arena_reset(arena_t *arena) {
	if(!arena) return;
	arena->bump_pointer =arena->reserva;
	arena->len = 0;
	arena->error = arena_error_ok;
}

// deletar e devolver o espaco
static inline void arena_destroy(arena_t *arena) {
	if(!arena) return;
	free(arena->reserva);
	arena->reserva = NULL;
	arena->bump_pointer =NULL;
	arena->len=0;
	arena->capacidade=0;
	free(arena);
}



