#pragma once

#include <stdlib.h>
#include <stddef.h>
#include "arena.h"
#include <string.h>
/*
 * esse header vai servir pra renderizacao do tabuleiro,
 * leitura dos comandos do jogador e mensagens do placar/status	
 */
typedef enum {
	string_error_ok=0,
	string_error_alloc,
}string_error_t;
typedef struct {
	char *data;	 	// ponteiro para o buffer de caracteres
	size_t len;		// qtd. de caracteres atuais (sem '/0')
	size_t capacidade;	// capacidade total alocada do buffer
	string_error_t error;	// erro interno
}string_t;

// ciclo de vida
static inline int string_p_init(string_t *string, size_t capacidade) {
	if(capacidade==0) capacidade= 1;
	string->capacidade = capacidade;
	string->len = 0;
	string->data = malloc(capacidade);
	if(string->data == NULL) {
		string->error = string_error_alloc;
		return 1;
	}
	string->data[0] = '\0'; // inicializa como string vazia válida
	string->error = string_error_ok;
	return 0;
}
static inline int string_p_init_cstr(string_t *string, const char *src){
	if(!src) src = "";
	size_t len = strlen(src);
	if(string_p_init(string, len+1) !=0) {
		return 1;
	}
	memcpy(string->data, src, len+1);
	string->len = len;
	return 0;
}

static inline string_t *string_init(size_t capacidade ){
	string_t *string=malloc(sizeof(string_t));
	if(string == NULL) return NULL;
	if(string_p_init(string, capacidade)!=0){
		free(string);
		return NULL;
	}
	return string;
}

static inline void string_p_destroy(string_t *string){
	if(!string) return;
	if(string->data) {
		free(string->data);
		string->data=NULL;
	}

	string->len = 0;
	string->capacidade = 0;
}
static inline void string_destroy(string_t *string){
	if(!string) return;
	string_p_destroy(string);
	free(string);
}

// append -> "anexar"; colocar um trecho de texto em um 
// outro texto já existente.
static inline int string_append(string_t *string, const char *extra){
	if(!string || !extra) return 1;
	size_t extra_len = strlen(extra);
	if(extra_len==0) return 0;

	size_t nova_len = string->len + extra_len;

	if(nova_len + 1 > string->capacidade) {
		size_t nova_capacidade = string->capacidade*2;
		if(nova_capacidade<nova_len+1){
			nova_capacidade = nova_len+1;
		}


	char *novo_data = realloc(string->data, nova_capacidade);
	if(novo_data==NULL) {
		string->error =string_error_alloc;
		return 1;
	}

	string->data=novo_data;
	string->capacidade=nova_capacidade;
	}
	memcpy(string->data + string->len, extra, extra_len);

	string->len=nova_len;
	string->data[string->len]='\0';
	string->error = string_error_ok;
	return 0;
}
static inline int string_push_char(string_t *string, char c){
	if(!string || !c) return 1;
	size_t nova_len = string->len+1;
	
	if(nova_len+1>string->capacidade) {
		size_t nova_capacidade = string->capacidade*2;
		if(nova_capacidade<nova_len+1)	
			nova_capacidade = nova_len+1;
		char *novo_data = realloc(string->data, nova_capacidade);
		if(novo_data==NULL){string->error = string_error_alloc; return 1;}
	string->data=novo_data;
	string->capacidade=nova_capacidade;
	}

	string->data[string->len] = c;
	string->data[string->len+1]='\0';
	string->len=nova_len;

	return 0;
}
