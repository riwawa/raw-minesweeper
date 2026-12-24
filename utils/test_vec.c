#include <stdio.h>
#include <assert.h>
#include "vec.h" // ajuste o caminho se necessário

void test_vetor_dinamico(void) {
    printf("=== TESTANDO VETOR DINÂMICO ===\n\n");

    vec_t v;
    // 1. Inicializa com capacidade pequena (2 elementos) para testar a expansão
    assert(vec_p_init(&v, 2) == 0);
    assert(v.len == 0);
    assert(v.capacidade == 2);

    // 2. Inserção (vec_push)
    printf(" Inserindo 10, 20...\n");
    assert(vec_push(&v, 10) == 0);
    assert(vec_push(&v, 20) == 0);
    assert(v.len == 2);

    // Impressão inicial
    printf("    Estado do vetor: ");
    vec_print(&v); // Esperado:

    // 3. Forçar o realloc (terceiro elemento ultrapassa capacidade 2)
    printf("\n Inserindo 30 (forçando expansão com realloc)...\n");
    assert(vec_push(&v, 30) == 0);
    assert(v.len == 3);
    assert(v.capacidade >= 4); // Capacidade deve ter dobrado

    printf("    Estado do vetor: ");
    vec_print(&v); // Esperado:

    // 4. Busca (vec_find)
    printf("\n Testando busca...\n");
    ssize_t pos20 = vec_find(&v, 20);
    ssize_t pos99 = vec_find(&v, 99);
    assert(pos20 == 1); // 20 está no índice 1
    assert(pos99 == -1); // 99 não existe no vetor
    printf("    - Número 20 encontrado no índice: %ld (OK)\n", pos20);
    printf("    - Número 99 não encontrado: %ld (OK)\n", pos99);

    // 5. Remoção (vec_remove_at)
    printf("\n Removendo elemento do índice 1 (número 20)...\n");
    assert(vec_remove_at(&v, 1) == 0);
    assert(v.len == 2);

    printf("    Estado do vetor após remoção: ");
    vec_print(&v); // Esperado:

    // 6. Destruição de memória
    vec_p_destroy(&v);
    assert(v.dados == NULL);
    assert(v.len == 0);

    printf("\n✅ TODOS OS TESTES PASSARAM COM SUCESSO!\n");
}

int main(void) {
    test_vetor_dinamico();
    return 0;
}

