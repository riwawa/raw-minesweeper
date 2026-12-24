#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>

#include "arena.h"

void test_init(void) {
    printf("[TESTE 1] Inicializacao... ");

    arena_t arena_local;
    int res = arena_p_init(&arena_local, 512);
    assert(res == 0);
    assert(arena_local.capacidade == 512);
    assert(arena_local.len == 0);
    assert(arena_local.reserva != NULL);
    assert(arena_local.bump_pointer == arena_local.reserva);
    assert(arena_local.error == arena_error_ok);
    free(arena_local.reserva);

    arena_t *arena = arena_init(1024);
    assert(arena != NULL);
    assert(arena->capacidade == 1024);
    assert(arena->len == 0);
    assert(arena->reserva != NULL);
    assert(arena->bump_pointer == arena->reserva);
    assert(arena->error == arena_error_ok);

    arena_destroy(arena);
    printf("OK!\n");
}

void test_alloc(void) {
    printf("[TESTE 2] Alocacao e escrita... ");

    arena_t *arena = arena_init(256);
    assert(arena != NULL);

    int *num = (int *)arena_alloc(arena, sizeof(int));
    assert(num != NULL);
    *num = 1337;
    assert(*num == 1337);
    assert(arena->len == sizeof(int));

    char *texto = (char *)arena_alloc(arena, 10);
    assert(texto != NULL);
    strcpy(texto, "Hopant");
    assert(strcmp(texto, "Hopant") == 0);
    assert(arena->len == sizeof(int) + 10);

    arena_destroy(arena);
    printf("OK!\n");
}

void test_overflow(void) {
    printf("[TESTE 3] Limite de capacidade... ");

    arena_t *arena = arena_init(100);
    assert(arena != NULL);

    void *p1 = arena_alloc(arena, 80);
    assert(p1 != NULL);
    assert(arena->error == arena_error_ok);

    void *p2 = arena_alloc(arena, 30);
    assert(p2 == NULL);
    assert(arena->error == arena_error_alloc);

    arena_destroy(arena);
    printf("OK!\n");
}

void test_reset(void) {
    printf("[TESTE 4] Reset... ");

    arena_t *arena = arena_init(100);
    assert(arena != NULL);

    void *p1 = arena_alloc(arena, 100);
    assert(p1 != NULL);
    assert(arena->len == 100);

    arena_reset(arena);
    assert(arena->len == 0);
    assert(arena->bump_pointer == arena->reserva);
    assert(arena->error == arena_error_ok);

    int *novo_num = (int *)arena_alloc(arena, sizeof(int));
    assert(novo_num != NULL);
    *novo_num = 99;
    assert(*novo_num == 99);

    arena_destroy(arena);
    printf("OK!\n");
}

int main(void) {
    printf("=========================================\n");
    printf("      EXECUTANDO TESTES DA ARENA         \n");
    printf("=========================================\n");

    test_init();
    test_alloc();
    test_overflow();
    test_reset();

    printf("=========================================\n");
    printf("  TODOS OS TESTES PASSARAM COM SUCESSO!  \n");
    printf("=========================================\n");
    return 0;
}

