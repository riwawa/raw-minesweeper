#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>

#include "string.h"

void test_init(void) {
    printf("[TESTE 1] Inicializacao de Strings... ");

    // 1. Teste: string_p_init (alocacao de capacidade na pilha)
    string_t s1;
    int res1 = string_p_init(&s1, 50);
    assert(res1 == 0);
    assert(s1.capacidade == 50);
    assert(s1.len == 0);
    assert(s1.data != NULL);
    assert(s1.data[0] == '\0');
    assert(s1.error == string_error_ok);
    string_p_destroy(&s1);

    // 2. Teste: string_p_init_cstr (texto pronto na pilha)
    string_t s2;
    int res2 = string_p_init_cstr(&s2, "Hopant");
    assert(res2 == 0);
    assert(s2.len == 6);
    assert(s2.capacidade == 7); // 6 caracteres + 1 para o '\0'
    assert(strcmp(s2.data, "Hopant") == 0);
    assert(s2.error == string_error_ok);
    string_p_destroy(&s2);

    // 3. Teste: string_init (struct e buffer alocados no Heap)
    string_t *s3 = string_init(30);
    assert(s3 != NULL);
    assert(s3->capacidade == 30);
    assert(s3->len == 0);
    assert(s3->data != NULL);
    assert(s3->error == string_error_ok);
    string_destroy(s3);

    printf("OK!\n");
}

void test_append(void) {
    printf("[TESTE 2] Append e realocacao de memoria... ");

    string_t s;
    string_p_init_cstr(&s, "Hopant"); // len = 6, capacidade = 7
    assert(strcmp(s.data, "Hopant") == 0);

    // Append 1: Juntar " C" -> "Hopant C" (len = 8)
    // Ultrapassa a capacidade 7 -> deve realocar e expandir
    int res = string_append(&s, " C");
    assert(res == 0);
    assert(s.len == 8);
    assert(s.capacidade >= 9); // Garantir espaco para o texto + '\0'
    assert(strcmp(s.data, "Hopant C") == 0);

    // Append 2: Juntar mais um trecho longo
    string_append(&s, " - Utils");
    assert(s.len == 16);
    assert(strcmp(s.data, "Hopant C - Utils") == 0);

    string_p_destroy(&s);
    printf("OK!\n");
}

int main(void) {
    printf("=========================================\n");
    printf("      EXECUTANDO TESTES DE STRING        \n");
    printf("=========================================\n");

    test_init();
    test_append();

    printf("=========================================\n");
    printf("  TODOS OS TESTES PASSARAM COM SUCESSO!  \n");
    printf("=========================================\n");
    return 0;
}


