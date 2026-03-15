#ifndef __CACHE_H__
#define __CACHE_H__

#include <unistd.h>
#include "pedidos.h"
#include "estruturas.h"
#include <glib.h>
typedef struct cache_entry {
    index_t documento;           
    uint64_t ultimoAcesso; //chamar funcao time()
    uint64_t nAcessos;     
} cache_entry_t;


typedef struct {
    cache_entry_t *entradas;     
    int capacidade;               
    int ocupacao;                   
} cache_t;

// Variável global para a cache
extern cache_t cache;

index_t *encontraNaCache(uint64_t key);
void adicionaCache(index_t *document);
void removerDaCache(uint64_t key);
void initCache(int tamamho);
void freeCache();

#endif