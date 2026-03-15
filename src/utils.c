#include "utils.h"
#include "cache.h"
#define DEBUG
#ifdef DEBUG

/**
 * Imprime as informações de um documento para fins de diagnóstico
 *
 * Esta função apresenta todos os detalhes de um documento, incluindo título,
 * autores, ano, caminho e chave.
 *
 * @param doc Apontador para a estrutura que contém as informações do documento
 *
 * @note Não imprime nada se o apontador for NULL
 * @note Esta função só está ativa quando a macro DEBUG está definida
 */
void printDoc(index_t *doc)
{
    if (!doc)
        return;
    entrada_t informacao = doc->informacao;
    printf("Titulo: %s \nAutores: %s \nAno: %d \nPath: %s\nKey: %ld\n", informacao.title, informacao.authors, informacao.year, informacao.path, doc->key);
}

/**
 * Imprime uma mensagem de erro para o fluxo de erro padrão
 *
 * Esta função formata e apresenta uma mensagem com prefixo "ERROR" no fluxo de
 * erro padrão (stderr).
 *
 * @param msg A mensagem de erro a ser apresentada
 *
 * @note Esta função só está ativa quando a macro DEBUG está definida
 */
void error(const char *msg)
{
    fprintf(stderr, "- ERROR: %s\n", msg);
}

/**
 * Imprime uma mensagem de aviso para o fluxo de saída padrão
 *
 * Esta função formata e apresenta uma mensagem com prefixo "WARN" no fluxo de
 * saída padrão (stdout).
 *
 * @param msg A mensagem de aviso a ser apresentada
 *
 * @note Esta função só está ativa quando a macro DEBUG está definida
 */
void warn(const char *msg)
{
    fprintf(stdout, "- WARN: %s\n", msg);
}

/**
 * Imprime uma mensagem informativa para o fluxo de saída padrão
 *
 * Esta função formata e apresenta uma mensagem com prefixo "INFO" no fluxo de
 * saída padrão (stdout).
 *
 * @param msg A mensagem informativa a ser apresentada
 *
 * @note Esta função só está ativa quando a macro DEBUG está definida
 */
void info(const char *msg)
{
    fprintf(stdout, "- INFO: %s\n", msg);
}

/**
 * Imprime um array de chaqves utilizando chamadas ao sistema
 *
 * Esta função apresenta um array de valores uint64_t utilizando chamadas
 * diretas ao sistema write(), formatando-os como uma lista entre parêntesis
 * retos.
 *
 * @param array Apontador para o array de valores a imprimir
 * @param n     Número de elementos no array
 *
 * @note Esta função só está ativa quando a macro DEBUG está definida
 * @note Não imprime nada se o apontador for NULL
 */
void printArray(uint64_t *array, int n)
{
    if (!array)
        return;
    write(STDOUT_FILENO, "[", 1);

    for (int i = 0; i < n; i++)
    {
        char buffer[32];
        int len = snprintf(buffer, sizeof(buffer), "%lu", array[i]);
        write(STDOUT_FILENO, buffer, len);
        if (i != n - 1)
        {
            write(STDOUT_FILENO, ", ", 2);
        }
    }

    write(STDOUT_FILENO, "]\n", 2);
}

/**
 * Imprime o conteúdo atual da cache para fins de diagnóstico
 *
 * Esta função apresenta todos os documentos armazenados na cache, incluindo as
 * suas chaves e índices na estrutura de cache.
 *
 * @note Não imprime nada se a cache estiver desativada
 * @note Esta função só está ativa quando a macro DEBUG está definida
 */
void printCache()
{
    if (!cache.entradas)
    {
        printf("Cache deasativada\n");
        return;
    }
    for (int i = 0; i < cache.ocupacao; i++)
    {
        printf("Entrada da cache numero %d, tem a key %ld\n", i, cache.entradas[i].documento.key);
    }
}

#else

void printDoc(index_t *doc __attribute_maybe_unused__)
{
}

void error(const char *msg __attribute_maybe_unused__)
{
}

void warn(const char *msg __attribute_maybe_unused__)
{
}

void info(const char *msg __attribute_maybe_unused__)
{
}

void printArray(uint64_t *array __attribute_maybe_unused__, int n __attribute_maybe_unused__)
{
}

void printArray2(uint64_t *array __attribute_maybe_unused__, int n __attribute_maybe_unused__)
{
}

#endif