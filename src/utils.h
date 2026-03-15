#ifndef __UTILS_H__
#define __UTILS_H__
#include "estruturas.h"
#include <stdio.h>
void printDoc(index_t *doc);

#define MSG_RECUPERACAO_INDICE "Ultimo indice recuperado: %lu"

void warn(const char *);
void info(const char *);
void error(const char *);
void printArray(uint64_t *array, int n);
void printArray2(uint64_t *array, int n);
void printCache();
#endif