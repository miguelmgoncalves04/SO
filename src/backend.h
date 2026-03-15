#ifndef __BACKEND_H__
#define __BACKEND_H__
#include <stdint.h>
#include "estruturas.h"

uint64_t insereNovoDoc(int fdBaseDados, entrada_t, char *, resposta_t *);
void procuraPorKey(int fd, uint64_t key, int pipeCliente, resposta_t *resposta, char *folder);
int leDoc(int pos);
/**
 * funcao para a opcao "-l"
 *
 * @return -1 caso o documento nao esteja na base de dados, >= 0 para o numero de linhas
 */
int procuraLinhasKeyWord(uint64_t key, char *keyword, char *folder, index_t *);
int abreBaseDados();

/**
 * Le os metadados da base de dados.
 *
 * @return 1 no caso de error, 0 se sucesso
 */
int recuperaBaseDados(int fd);
void deleteKey(uint64_t key, resposta_t *resposta);
void listarKeys(char *keyword, int nProcessos, resposta_t *resposta, char *folder);
#endif