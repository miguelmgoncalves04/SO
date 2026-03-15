#include "cache.h"
#include "utils.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

cache_t cache;
/**
 * Inicializa a estrutura de cache com a capacidade especificada
 *
 * Esta função aloca memória para a cache e inicializa os seus contadores. Se o
 * tamanho for menor ou igual a zero, a cache é desativada.
 *
 * @param tamanho Número máximo de documentos que a cache pode armazenar
 *
 * @note Se não for possível alocar a memória necessária, o programa termina com
 *       erro de alocação
 */
void initCache(int tamamho)
{
    if (tamamho <= 0)
    {
        cache.entradas = NULL;
        cache.capacidade = 0;
        cache.ocupacao = 0;
        info("Cache desativada (tamanho <= 0)");
        return;
    }

    cache.entradas = malloc(tamamho * sizeof(cache_entry_t));
    cache.capacidade = tamamho;
    cache.ocupacao = 0;

    char msg[70];
    sprintf(msg, "Cache inicializada com capacidade para %d documentos", tamamho);
    info(msg);
}

/**
 * Liberta os recursos utilizados pela cache
 *
 * Esta função liberta a memória alocada para a cache e reinicia os contadores.
 * Não tem efeito se a cache já estiver desativada.
 */
void freeCache()
{
    if (cache.entradas == NULL)
        return;
    free(cache.entradas);
    cache.entradas = NULL;
    cache.ocupacao = 0;
    cache.capacidade = 0;
}

/**
 * Procura um documento na cache pela sua chave
 *
 * Esta função verifica se existe um documento com a chave especificada na
 * cache. Se encontrado, atualiza os contadores de acesso e cria uma cópia do
 * documento.
 *
 * @param key Chave do documento a procurar
 *
 * @return Apontador para uma cópia do documento encontrado, ou NULL se o
 *         documento não estiver na cache ou se a cache estiver desativada
 *
 * @note O invocador DEVE libertar a memória retornada usando free() quando esta
 *       não for mais necessária
 */
index_t *encontraNaCache(uint64_t key)
{
    if (cache.entradas == NULL)
        return NULL;
    char msg[100];
    sprintf(msg, "procurando documento %lu na cache", key);
    info(msg);
    for (int i = 0; i < cache.ocupacao; i++)
    {
        if (cache.entradas[i].documento.key == key && cache.entradas[i].documento.estado != DEL)
        {

            cache.entradas[i].ultimoAcesso = time(NULL);
            cache.entradas[i].nAcessos++;

            index_t *result = malloc(sizeof(index_t));
            memcpy(result, &cache.entradas[i].documento, sizeof(index_t));
            // sprintf(msg, "encontrado documento %lu na cache", key);
            // info(msg);
            return result;
        }
    }
    return NULL;
}

/**
 * Seleciona uma entrada na cache para ser substituída
 *
 * Esta função implementa a política de substituição LFU (Least Frequently
 * Used), escolhendo a entrada com o menor número de acessos para ser
 * substituída.
 *
 * @return Índice da entrada escolhida para substituição
 *
 * @note Esta função é privada (static) e usada apenas internamente
 */
static int escolheVitima()
{
    uint64_t menorNAcesso = cache.entradas[0].nAcessos;
    int vitima = 0;
    for (int i = 1; i < cache.ocupacao; i++)
    {
        if (cache.entradas[i].nAcessos < menorNAcesso)
        {
            menorNAcesso = cache.entradas[i].nAcessos;
            vitima = i;
        }
    }

    return vitima;
}

/**
 * Adiciona ou atualiza um documento na cache
 *
 * Esta função verifica se o documento já existe na cache. Se existir, atualiza
 * os seus dados. Caso contrário, adiciona o documento numa posição livre ou
 * substitui um documento menos utilizado se a cache estiver cheia.
 *
 * @param document Apontador para o documento a ser adicionado ou atualizado
 *
 * @note Implementa a política LFU (Least Frequently Used) para substituição
 * @note Não tem efeito se a cache estiver desativada
 */
void adicionaCache(index_t *document)
{
    if (!cache.entradas)
        return;
    // verificar se ja existe
    char msg[100];
    sprintf(msg, "adicionando documento %lu na cache", document->key);
    info(msg);
    for (int i = 0; i < cache.ocupacao; i++)
    {
        if (cache.entradas[i].documento.key == document->key)
        {
            sprintf(msg ,"documento %lu ja se encontra na cache", document->key);
            info(msg);
            memcpy(&cache.entradas[i].documento, document, sizeof(index_t));
            cache.entradas[i].ultimoAcesso = time(NULL);
            cache.entradas[i].nAcessos++;
            return;
        }
    }
    if (cache.ocupacao >= cache.capacidade)
    {
        // (LFU) least frequently used
        int vitima = escolheVitima();
        sprintf(msg, "Removendo o documento com key %ld da cache", cache.entradas[vitima].documento.key);
        info(msg);
        memcpy(&cache.entradas[vitima].documento, document, sizeof(index_t));
        cache.entradas[vitima].ultimoAcesso = time(NULL);
        cache.entradas[vitima].nAcessos = 1;
    }
    else
    {
        memcpy(&cache.entradas[cache.ocupacao].documento, document, sizeof(index_t));
        cache.entradas[cache.ocupacao].ultimoAcesso = time(NULL);
        cache.entradas[cache.ocupacao].nAcessos = 1;
        cache.ocupacao++;
    }
}

/**
 * Remove um documento da cache pela sua chave
 *
 * Esta função procura um documento com a chave especificada e remove-o da
 * cache, reorganizando as entradas para manter a contiguidade dos dados.
 *
 * @param key Chave do documento a remover
 *
 * @note Não tem efeito se a cache estiver desativada ou se o documento não for
 *       encontrado
 */
void removerDaCache(uint64_t key)
{
    if (!cache.entradas)
        return;
    int encontrado = 0;
    char msg[100];
    for (int i = 0; !encontrado && i < cache.ocupacao; i++)
    {
        if (cache.entradas[i].documento.key == key)
        {

            for (int j = i; j < cache.ocupacao - 1; j++)
            {
                cache.entradas[j] = cache.entradas[j + 1];
            }
            cache.ocupacao--;
            encontrado = 1;
        }
    }
    if (encontrado)
    {
        sprintf(msg, "Removendo documento %lu da cache", key);
        info(msg);
    }
}
