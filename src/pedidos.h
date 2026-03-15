#ifndef __PEDIDOS_H__
#define __PEDIDOS_H__

#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#define FIFO_CLIENTE "../tmp/fifo-%d"
#define FIFO_PARTILHADO "../tmp/fifoPartilhado"
#define FIFO_CACHE "../tmp/fifoCache"
enum OPERACOES
{
    ADICIONAR = 0,
    CONSULTAR,
    APAGAR,
    LISTAR,
    PROCURAR,
    PARAR,
    UPDATE_CACHE,
    ESPERAR,
    IMPRIMIR_CACHE
};

#define SUCESSO 0
#define FALHOU 7
#define PATH_SIZE 64
#define AUTHORS_SIZE 200
#define TITLE_SIZE 200
#define MAX_SIZE_PARAMETERS 512
#define MAX_KEYWORD 200
typedef struct entrada
{
    char title[TITLE_SIZE];
    char authors[AUTHORS_SIZE];
    char path[PATH_SIZE];
    uint32_t year;
} entrada_t;

typedef struct pedido
{
    uint8_t op;
    pid_t pidCliente;
} pedido_t;

typedef struct resposta
{
    pid_t pidCliente;
    uint8_t ret;
    union
    {
        uint64_t key;
        entrada_t consultar;
        uint64_t nLinhas;
        struct listar
        {
            uint64_t tamamho;
            uint64_t *chaves;
        } listar_t;
    };

} resposta_t;

#endif