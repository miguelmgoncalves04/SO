#ifndef __ESTRUTURAS_H__
#define __ESTRUTURAS_H__

#include <stdint.h>

#define DEL 0
#define PREENCHIDO 1

#include "pedidos.h"

typedef struct index
{
    uint64_t tamanho;
    uint8_t estado;
    uint64_t key;
    entrada_t informacao;
} index_t;

// typedef struct ArraysPids
// {
//     pid_t *array;
//     int tamanho;
//     int ocupacao;
// } esperar_t;

#endif