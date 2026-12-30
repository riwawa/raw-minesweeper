#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
typedef enum {
	vec_error_ok = 0,
	vec_error_alloc,
	vec_error_invalid,
}vec_error_t;
typedef struct {
	int *dados;
	size_t len;
	size_t capacidade;
	vec_error_t error;
}vec_t;

static inline int vec_p_init(vec_t *vec, size_t capacidade) {
	if(!vec) return 1;
	vec->capacidade = capacidade;
	vec-> len = 0;
	vec->dados = malloc(capacidade*sizeof(int));
	if(vec->dados == NULL) {
		vec->error = vec_error_alloc;
		return 1; 
	}
	vec->error = vec_error_ok;
	return 0;
}

static inline vec_t *vec_init(size_t capacidade) {
	vec_t *vec = malloc(sizeof(vec_t));
	if(vec==NULL) return NULL;
	if(vec_p_init(vec, capacidade)!=0){
		free(vec);
		return NULL;
	}
	return vec;
}
static inline void vec_p_destroy(vec_t *vec) {
	if(!vec) return;
	if(vec->dados) {
		free(vec->dados);
		vec->dados=NULL;
	}
	vec->len=0;
	vec->capacidade=0;
}

static inline void vec_destroy(vec_t *vec) {
	if(!vec) return;
	vec_p_destroy(vec);
	free(vec);
}

static inline int vec_push(vec_t *vec, int valor) {
	if(!vec) return 1;
	if(vec->len == vec->capacidade) {
		size_t nova_capacidade =(vec->capacidade*2==0) ? 4 : vec->capacidade*2;

		int *novo_dado = realloc(vec->dados, nova_capacidade*sizeof(int));
		if(novo_dado == NULL) {
			vec->error = vec_error_alloc;
			return 1;
		}

		vec->dados=novo_dado;
		vec->capacidade=nova_capacidade;
	}	
		vec->dados[vec->len] = valor;
		vec->len++;

		vec->error = vec_error_ok;
		return 0;
		
	
}

static inline int vec_remove_at(vec_t *vec, size_t indice){
	if(!vec) return 1;

	if(indice >= vec->len) {
		vec->error = vec_error_invalid;
		return 1;
	}
	for(size_t i = indice; i < vec->len-1; i++){
		vec->dados[i] = vec->dados[i+1];
	}
	vec->len--;
	vec->error=vec_error_ok;

	return 0;
}

static inline ssize_t vec_find(const vec_t *vec, int valor){
	if(!vec) return -1;

	for(size_t i = 0; i < vec->len; i++) {
		if(vec->dados[i] == valor) return (ssize_t)i;
	}

	return -1;
}

static inline void vec_print(vec_t *vec) {
	if(!vec) {
		printf("(null)\n");
		return;
	}
	printf("[");
	for(size_t i = 0; i < vec->len;i++){
		printf("%d", vec->dados[i]);
		if(i<vec->len-1) {printf(", ");}
	}
	printf("]\n");
}
