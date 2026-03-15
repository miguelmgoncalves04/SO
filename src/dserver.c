
#include "backend.h"
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "estruturas.h"
#include "utils.h"
#include "cache.h"

#define DEFAULT_BLOCK_SIZE 512

/**
 * Processa pedidos de atualização da cache
 *
 * Esta função recebe um pedido para atualizar a cache, lê a chave e informações
 * do documento do FIFO do cliente, e adiciona o documento à cache.
 *
 * @param pedido Estrutura com informações do tipo de pedido e PID do cliente
 *
 * @return 0 em caso de sucesso
 *
 * @note Não tem efeito se a cache estiver desativada
 */
int trataCache(pedido_t pedido)
{
    info("UPDATE_CACHE");
    if (!cache.capacidade)
    {
        warn("cache desativada");
        return 0;
    }
    char fifo_name[100];
    sprintf(fifo_name, FIFO_CLIENTE, pedido.pidCliente);
    index_t index;
    index.estado = PREENCHIDO;
    index.tamanho = sizeof(index_t);
    int fdCache = open(fifo_name, O_RDONLY);
    read(fdCache, &index.key, sizeof(uint64_t));
    // perror("read cache");
    read(fdCache, &index.informacao, sizeof(entrada_t));
    close(fdCache);
    // perror("read cache");
    adicionaCache(&index);
    unlink(fifo_name);
    return 0;
}

/**
 * Processa os pedidos recebidos pelo servidor
 *
 * Esta função é o núcleo do servidor, recebendo e processando todos os tipos de
 * pedidos (consulta, adição, remoção, listagem, pesquisa) dos clientes. Para
 * cada pedido, cria um processo filho dedicado para o tratamento.
 *
 * @param fdPartilhado Descritor do FIFO partilhado para receber pedidos
 * @param fdBaseDados  Descritor da base de dados para operações de
 * leitura/escrita
 * @param exit         Apontador para variável de controlo de terminação
 * @param folder       Diretório base onde os documentos estão armazenados
 *
 * @return 0 em caso de sucesso, 1 em caso de erro
 */
int trataPedido(int fdPartilhado, int fdBaseDados, int *exit, char *folder)
{
    ssize_t bytes_lidos;
    pedido_t pedido;
    char keyword[MAX_KEYWORD];
    uint64_t key;
    resposta_t resposta;
    entrada_t entrada;
    bytes_lidos = read(fdPartilhado, &pedido, sizeof(pedido_t));

    if (bytes_lidos == 0)
    {
        return 0;
    }
    if (bytes_lidos != sizeof(pedido_t))
    {
        error("Erro ao ler pedido");
        // _exit(0);
        return 0;
    }
    if (pedido.op == UPDATE_CACHE)
    {
        info("Pedido update cache");
        return trataCache(pedido);
    }
    char msg[100];
    sprintf(msg, "OP: %u, %d", pedido.op, pedido.pidCliente);
    info(msg);
    // printf("--%ld, %d\n", bytes_lidos, pedido.pidCliente);
    if (pedido.op == ESPERAR)
    {
        info("ESPERAR");
        // char msg[50];
        sprintf(msg, "PID: %d", pedido.pidCliente);
        info(msg);
        waitpid(pedido.pidCliente, NULL, 0);
        return 0;
    }
    else if (pedido.op == IMPRIMIR_CACHE)
    {
        if (!cache.entradas)
        {
            warn("Cache desativada");
        }
        else
        {
            info("IMPRIMIR_CACHE");
            pid_t pid = fork();
            switch (pid)
            {
            case 0:
                /* code */
                printCache();
                pedido_t esperar;
                esperar.op = ESPERAR;
                esperar.pidCliente = getpid();
                int fd = open(FIFO_PARTILHADO, O_WRONLY);
                write(fd, &esperar, sizeof(pedido_t));
                close(fd);
                close(fdPartilhado);
                _exit(0);
                break;
            case -1:
                perror("fork");
                break;
            default:
                return 0;
                break;
            }
        }
    }
    char fifo_name[100];
    sprintf(fifo_name, FIFO_CLIENTE, pedido.pidCliente);
    if (pedido.op == PARAR)
    {
        info("PARAR");
        uint8_t res = 0;
        int fdCLiente = open(fifo_name, O_WRONLY);
        write(fdCLiente, &res, sizeof(uint8_t));
        *exit = 1;
        return 0;
    }
    // int pipeCliente = abrePipe(pedido.pidCliente);
    int fdCLiente = open(fifo_name, O_RDONLY);
    if (fdCLiente == -1)
    {
        sprintf(msg, "Erro ao abrir o fifo do cliente em '" FIFO_CLIENTE "'", pedido.pidCliente);
        perror(msg);
        // _exit(1);
        return 1;
    }

    info("Processar o pedido");

    switch (pedido.op)
    {
    case ADICIONAR:
    {
        info("ADICIONAR");
        read(fdCLiente, &entrada, sizeof(entrada_t));
        close(fdCLiente);
        resposta.key = insereNovoDoc(fdBaseDados, entrada, folder, &resposta);
        pid_t pid = fork();
        switch (pid)
        {
        case 0:
            /* code */
            fdCLiente = open(fifo_name, O_WRONLY);
            write(fdCLiente, &resposta, sizeof(resposta_t));
            pedido_t esperar;
            esperar.op = ESPERAR;
            esperar.pidCliente = getpid();
            int fd = open(FIFO_PARTILHADO, O_WRONLY);
            write(fd, &esperar, sizeof(pedido_t));
            close(fd);
            close(fdPartilhado);

            _exit(0);
            break;

        default:
            break;
        }
        break;
    }
    case CONSULTAR:
    {
        info("criando filho para Consulta");
        read(fdCLiente, &key, sizeof(uint64_t));
        pid_t pid = fork();
        switch (pid)
        {
        case 0:
        {
            /* code */
            info("CONSULTAR");
            procuraPorKey(fdBaseDados, key, fdCLiente, &resposta, folder);
            close(fdCLiente);
            fdCLiente = open(fifo_name, O_WRONLY);
            write(fdCLiente, &resposta, sizeof(resposta_t));
            info("Filho consulta saindo");
            close(fdCLiente);
            // update cache
            if (resposta.ret == SUCESSO && cache.capacidade > 0)
            {
                int fd = open(FIFO_PARTILHADO, O_WRONLY);
                pedido_t pedido;
                pedido.op = UPDATE_CACHE;
                pedido.pidCliente = getpid();
                char fifo_name[100];
                sprintf(fifo_name, FIFO_CLIENTE, pedido.pidCliente);
                mkfifo(fifo_name, 0666);
                write(fd, &pedido, sizeof(pedido_t));
                int fdcache = open(fifo_name, O_WRONLY);
                close(fd);
                write(fdcache, &key, sizeof(uint64_t));
                write(fdcache, &resposta.consultar, sizeof(entrada_t));
                close(fdcache);
            }
            pedido_t esperar;
            esperar.op = ESPERAR;
            esperar.pidCliente = getpid();
            int fd = open(FIFO_PARTILHADO, O_WRONLY);
            write(fd, &esperar, sizeof(pedido_t));
            close(fd);
            close(fdPartilhado);
            // DEBUG NISTO

            _exit(0);
            break;
        }
        case -1:
            error("Erro ao criar filho");
            break;
        default:
            // pai
            // adicionaArray(pid);
            close(fdCLiente);
            break;
        }

        break;
    }
    case APAGAR:
    {
        info("APAGAR");
        read(fdCLiente, &key, sizeof(uint64_t));
        close(fdCLiente);
        // fdCLiente = open(fifo_name, O_WRONLY);
        removerDaCache(key);
        deleteKey(key, &resposta);
        pid_t pid = fork();
        switch (pid)
        {
        case 0:
            /* code */
            fdCLiente = open(fifo_name, O_WRONLY);
            write(fdCLiente, &resposta, sizeof(resposta_t));
            pedido_t esperar;
            esperar.op = ESPERAR;
            esperar.pidCliente = getpid();
            int fd = open(FIFO_PARTILHADO, O_WRONLY);
            write(fd, &esperar, sizeof(pedido_t));
            close(fd);
            close(fdPartilhado);
            _exit(0);
            break;
        default:
            break;
        }
        break;
    }
    case LISTAR:
    {
        info("Criando filho para listar");
        read(fdCLiente, keyword, MAX_KEYWORD);
        int nProcessos;
        read(fdCLiente, &nProcessos, sizeof(int));
        pid_t pid = fork();
        switch (pid)
        {
        case 0:
            /* filho */
            info("LISTAR");
            close(fdCLiente);
            resposta_t resposta;
            memset(&resposta, 0, sizeof(resposta_t));
            listarKeys(keyword, nProcessos, &resposta, folder);
            fdCLiente = open(fifo_name, O_WRONLY);
            write(fdCLiente, &resposta.ret, sizeof(resposta.ret));
            if (resposta.ret == FALHOU)
            {
                info("Filho listar saindo");
                close(fdCLiente);
                _exit(0);
            }
            write(fdCLiente, &resposta.pidCliente, sizeof(resposta.pidCliente));
            write(fdCLiente, &resposta.listar_t.tamamho, sizeof(resposta.listar_t.tamamho));
            if (resposta.listar_t.tamamho > 0)
            {
                // isto foi feito porque as nossas keys sao do tipo uint64_t, ou
                // seja, se nos tivermos uma base de dados com 8192 (2^13)
                // entradas, ele nao conseguia mandar todas as keys num so fifo
                // pois o limite dos fifos sao 65536 bytes, a solucao e' mandar
                // tudo em blocos
                size_t BLOCK_SIZE = DEFAULT_BLOCK_SIZE; // Tamanho do bloco em bytes (OBRIGATORIAMENTRE MU'LTIPLO DE 8)
                size_t tamanhoTotal = resposta.listar_t.tamamho * sizeof(uint64_t);
                size_t bytes_escritos = 0;

                while (bytes_escritos < tamanhoTotal)
                {
                    size_t restantes = tamanhoTotal - bytes_escritos;
                    size_t block_size = (restantes < BLOCK_SIZE) ? restantes : BLOCK_SIZE;

                    // tem o cast por causa de aritmetica de apontadores, se
                    // fosse um apontador para um uint64_t, iria andar 8 bytes de
                    // cada vez, como char so tem um byte, char* + x anda x * 1
                    // bytes
                    ssize_t escritos = write(fdCLiente, ((char *)resposta.listar_t.chaves) + bytes_escritos, block_size);

                    if (escritos < 0)
                    {
                        char erro[50];
                        sprintf(erro, "Erro ao escrever no FIFO: %s", strerror(errno));
                        error(erro);
                        break;
                    }

                    bytes_escritos += escritos;
                }
            }
            info("Filho listar saindo");
            close(fdCLiente);
            pedido_t esperar;
            esperar.op = ESPERAR;
            esperar.pidCliente = getpid();
            int fd = open(FIFO_PARTILHADO, O_WRONLY);
            write(fd, &esperar, sizeof(pedido_t));
            close(fd);
            close(fdPartilhado);
            _exit(0);
            break;
        case -1:
            error("Erro ao criar filho");
            break;
        default:
            // pai
            // adicionaArray(pid);
            close(fdCLiente);
            break;
        }

        break;
    }
    case PROCURAR:
        info("Criando filho para Procura");
        read(fdCLiente, &key, sizeof(uint64_t));
        read(fdCLiente, keyword, MAX_KEYWORD);
        pid_t pid = fork();
        switch (pid)
        {
        case 0:
            /* code */
            info("PROCURAR");
            close(fdCLiente);
            fdCLiente = open(fifo_name, O_WRONLY);
            index_t paraPorNaCache;
            int nLinhas = procuraLinhasKeyWord(key, keyword, folder, &paraPorNaCache);
            resposta.nLinhas = (nLinhas >= 0) ? nLinhas : 0;
            resposta.ret = (nLinhas >= 0) ? SUCESSO : FALHOU;
            write(fdCLiente, &resposta, sizeof(resposta_t));
            info("Filho Procura saindo");
            if (resposta.ret == SUCESSO && cache.capacidade > 0)
            {
                int fd = open(FIFO_PARTILHADO, O_WRONLY);
                pedido_t pedido;
                pedido.op = UPDATE_CACHE;
                pedido.pidCliente = getpid();
                char fifo_name[100];
                sprintf(fifo_name, FIFO_CLIENTE, pedido.pidCliente);
                mkfifo(fifo_name, 0666);
                write(fd, &pedido, sizeof(pedido_t));
                int fdcache = open(fifo_name, O_WRONLY);
                close(fd);
                write(fdcache, &paraPorNaCache.key, sizeof(uint64_t));
                write(fdcache, &paraPorNaCache.informacao, sizeof(entrada_t));
                close(fdcache);
            }
            close(fdCLiente);
            pedido_t esperar;
            esperar.op = ESPERAR;
            esperar.pidCliente = getpid();
            int fd = open(FIFO_PARTILHADO, O_WRONLY);
            write(fd, &esperar, sizeof(pedido_t));
            close(fd);
            close(fdPartilhado);
            _exit(0);
            break;
        case -1:
            error("Erro ao criar filho");
            break;
        default:
            // adicionaArray(pid);
            close(fdCLiente);
            break;
        }
        break;
    default:
        info("INVALIDO");
        error("Pedido inválido");
        break;
    }
    close(fdCLiente);
    // _exit(0);
    return 0;
}

/**
 * Cria o FIFO partilhado para receber pedidos dos clientes
 *
 * Esta função remove qualquer FIFO existente com o mesmo nome e cria um novo
 * FIFO para receber os pedidos dos clientes.
 *
 * @return O resultado da criação do FIFO (0 em caso de sucesso, -1 em erro)
 */

int criaFifoPartilhado()
{
    unlink(FIFO_PARTILHADO);
    int res = mkfifo(FIFO_PARTILHADO, 0666);
    return res;
}
/**
 * Ciclo principal do servidor
 *
 * Esta função mantém o servidor em execução, processando pedidos até que seja
 * solicitado o seu encerramento ou ocorra um erro.
 *
 * @param fdBaseDados Descritor da base de dados
 * @param folder      Diretório base onde os documentos estão armazenados
 *
 * @return 0 em caso de sucesso, código de erro em caso contrário
 *
 * @note Mantém um descritor aberto em modo de escrita para evitar o bloqueio do
 *       FIFO quando não há escritores
 */
int mainLoop(int fdBaseDados, char *folder)
{
    int error = 0;
    int exit = 0;
    int fdPartilhado = open(FIFO_PARTILHADO, O_RDONLY);
    int bloquear = open(FIFO_PARTILHADO, O_WRONLY);
    do
    {
        error = trataPedido(fdPartilhado, fdBaseDados, &exit, folder);
    } while (!exit && !error);
    close(fdPartilhado);
    close(bloquear);
    return error;
}

/**
 * Função principal do servidor
 *
 * Esta função inicializa os componentes do servidor, incluindo a cache e a base
 * de dados, cria os FIFOs necessários para comunicação e inicia o ciclo
 * principal.
 *
 * @param argc Número de argumentos da linha de comandos
 * @param argv Array com os argumentos da linha de comandos: argv[1] - Diretório
 *             dos documentos argv[2] - Tamanho da cache (opcional, 0 para
 *             desativar)
 *
 * @return 0 em caso de sucesso, 1 em caso de erro
 *
 * @note O tamanho da cache é opcional. Se não for especificado, a cache é
 * desativada.
 */
int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        char msg[BUFSIZ];
        sprintf(msg, "Para correr o servidor: dserver 'documente_folder' 'cache_size'");
        warn(msg);
        return 0;
    }
    char folder[BUFSIZ];
    sprintf(folder, "%s", argv[1]);
    int fdBaseDados;
    int cacheSize;
    if (argc == 2)
        cacheSize = 0;
    else
    {
        if (atoi(argv[2]) < 0)
        {
            error("Tamanho da cache deve ser maior do que 0");
            return 1;
        }
        else
            cacheSize = atoi(argv[2]);
    }
    initCache(cacheSize);
    // initArray();
    if ((fdBaseDados = abreBaseDados()) == -1)
    {
        error("Erro ao abrir a base de dados");
        return 1;
    }
    if (recuperaBaseDados(fdBaseDados))
    {
        error("base de dados corrompida");
        return 1;
    }
    int res;
    if ((res = criaFifoPartilhado()) == -1 && res != EEXIST)
    {
        error("Erro ao criar o fifo");
        return 1;
    }
    mainLoop(fdBaseDados, folder);
    // printCache();
    freeCache();
    unlink(FIFO_PARTILHADO);
    // info("A esperar Pelos filhos");
    // esperaArray();
    // info("Free array");
    // freeArray();
}

// nao apagar
// int main(int argc, char **argv)
// {
//     insereNovoDoc("teste", "Goncalo", 2025, "../cenasParaIndexar");
//     printf("#############\n\n");
//     insereNovoDoc("teste2", "Miguel", 2023, "../cenasParaIndexar");
//     printf("#############\n\n");
//     leDoc(0);
//     printf("#############\n\n");
//     leDoc(1);
//     printf("#############\n\n");
//     index_t *teste = procuraPorKey(1);
//     printDoc(teste);
//     free(teste);
// }