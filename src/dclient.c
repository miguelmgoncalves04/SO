#include "pedidos.h"
#include "utils.h"
#include "estruturas.h"

#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>

/**
 * Adiciona um novo documento à base de dados
 *
 * Esta função envia um pedido para adicionar um novo documento à base de dados,
 * incluindo o título, autores, ano e caminho do ficheiro. Após a adição,
 * apresenta a chave atribuída ou uma mensagem de erro.
 *
 * @param pedido    Estrutura com informações do tipo de pedido e PID do cliente
 * @param argv      Argumentos da linha de comandos com os dados do documento
 * @param fdOut     Descritor do FIFO para envio do pedido ao servidor
 * @param fifo_name Nome do FIFO para receber a resposta
 */
void adicionar(pedido_t pedido, char **argv, int fdOut, char *fifo_name)
{
    write(fdOut, &pedido, sizeof(pedido_t));
    close(fdOut);
    entrada_t entrada;
    entrada.year = atoi(argv[4]);
    strncpy(entrada.title, argv[2], TITLE_SIZE);
    strncpy(entrada.authors, argv[3], AUTHORS_SIZE);
    strncpy(entrada.path, argv[5], PATH_SIZE);

    int fdIn = open(fifo_name, O_WRONLY);

    info("WRITE");
    write(fdIn, &entrada, sizeof(entrada_t));
    close(fdIn);
    resposta_t resposta;
    fdIn = open(fifo_name, O_RDONLY);
    read(fdIn, &resposta, sizeof(resposta_t));
    close(fdIn);

    char msg[100];
    if (resposta.ret == FALHOU)
    {
        sprintf(msg, "O documento nao existe");
        info(msg);
    }
    else
    {
        sprintf(msg, "Key da entrada: %lu", resposta.key);
        info(msg);
    }
}

/**
 * Remove um documento da base de dados
 *
 * Esta função envia um pedido para marcar um documento como removido na base de
 * dados, utilizando a sua chave como identificador.
 *
 * @param pedido    Estrutura com informações do tipo de pedido e PID do cliente
 * @param argv      Argumentos da linha de comandos com a chave do documento
 * @param fdOut     Descritor do FIFO para envio do pedido ao servidor
 * @param fifo_name Nome do FIFO para receber a resposta
 */
void apagar(pedido_t pedido, char **argv, int fdOut, char *fifo_name)
{
    uint64_t key = atoi(argv[2]);
    write(fdOut, &pedido, sizeof(pedido_t));
    close(fdOut);
    int fdIn = open(fifo_name, O_WRONLY);
    write(fdIn, &key, sizeof(uint64_t));
    // close(fdOut);
    close(fdIn);
    fdIn = open(fifo_name, O_RDONLY);

    resposta_t buff;
    read(fdIn, &buff, sizeof(resposta_t));
    close(fdIn);

    if (buff.ret == FALHOU)
    {
        info("Falha ao apagar o documento");
    }
    else
    {
        fprintf(stdout, "Documento com key %lu apagado com sucesso\n", key);
    }
}
/**
 * Consulta um documento na base de dados pela sua chave
 *
 * Esta função envia um pedido para obter todas as informações de um documento
 * identificado pela sua chave. Apresenta o título, autores, ano e caminho caso
 * o documento exista.
 *
 * @param pedido    Estrutura com informações do tipo de pedido e PID do cliente
 * @param argv      Argumentos da linha de comandos com a chave do documento
 * @param fdOut     Descritor do FIFO para envio do pedido ao servidor
 * @param fifo_name Nome do FIFO para receber a resposta
 */
void consultar(pedido_t pedido, char **argv, int fdOut, char *fifo_name)
{
    uint64_t key = atoi(argv[2]);
    write(fdOut, &pedido, sizeof(pedido_t));
    close(fdOut);
    int fdIn = open(fifo_name, O_WRONLY);
    write(fdIn, &key, sizeof(uint64_t));
    close(fdIn);
    fdIn = open(fifo_name, O_RDONLY);
    resposta_t buff;
    read(fdIn, &buff, sizeof(resposta_t));
    if (buff.ret == FALHOU)
    {
        info("Nao ha documentos com essa key na base de dados");
    }
    else
    {
        // printf("---%ld---\n",strlen(buff.consultar.title));
        fprintf(stdout, "Titulo: %s\nAutores: %s\nAno: %u\nPath: %s\n", buff.consultar.title, buff.consultar.authors, buff.consultar.year, buff.consultar.path);
    }
    close(fdIn);
}

/**
 * Procura uma palavra-chave num documento específico
 *
 * Esta função envia um pedido para contar o número de linhas que contêm uma
 * palavra-chave específica num documento identificado pela sua chave.
 *
 * @param pedido    Estrutura com informações do tipo de pedido e PID do cliente
 * @param argv      Argumentos da linha de comandos com a chave e a
 * palavra-chave
 * @param fdOut     Descritor do FIFO para envio do pedido ao servidor
 * @param fifo_name Nome do FIFO para receber a resposta
 */
void procurar(pedido_t pedido, char **argv, int fdOut, char *fifo_name)
{
    uint64_t key = atoi(argv[2]);
    char *keyword = argv[3];
    write(fdOut, &pedido, sizeof(pedido_t));
    int fdIn = open(fifo_name, O_WRONLY);
    write(fdIn, &key, sizeof(uint64_t));
    write(fdIn, keyword, MAX_KEYWORD);
    close(fdIn);
    fdIn = open(fifo_name, O_RDONLY);
    resposta_t buff;
    read(fdIn, &buff, sizeof(resposta_t));
    close(fdIn);

    if (buff.ret == FALHOU)
    {
        info("Falha ao procurar palavra-chave ou documento não encontrado");
    }
    else
    {
        fprintf(stdout, "A quantidade de linhas que contem a palavra '%s' sao %lu no documento com key %lu\n",
                keyword, buff.nLinhas, key);
    }
}

/**
 * Lista todos os documentos que contêm uma palavra-chave específica
 *
 * Esta função envia um pedido para identificar todos os documentos que contêm
 * uma palavra-chave, apresentando as suas chaves. Utiliza processamento
 * paralelo para melhorar o desempenho.
 *
 * @param pedido    Estrutura com informações do tipo de pedido e PID do cliente
 * @param argv      Argumentos da linha de comandos com a palavra-chave
 * @param fdOut     Descritor do FIFO para envio do pedido ao servidor
 * @param fifo_name Nome do FIFO para receber a resposta
 * @param argc      Número de argumentos da linha de comandos
 *
 * @note Esta função implementa leitura por blocos para gerir grandes conjuntos
 *       de resultados que excedem o limite de tamanho dos FIFOs
 */
void listar(pedido_t pedido, char **argv, int fdOut, char *fifo_name, int argc)
{
    char *keyword = argv[2];
    int nProcessos;
    if (argc < 4)
        nProcessos = 1;
    else
        nProcessos = atoi(argv[3]);

    write(fdOut, &pedido, sizeof(pedido_t));
    close(fdOut);
    int fdIn = open(fifo_name, O_WRONLY);
    write(fdIn, keyword, MAX_KEYWORD);
    write(fdIn, &nProcessos, sizeof(int));
    close(fdIn);
    fdIn = open(fifo_name, O_RDONLY);

    // Ler a parte fixa da resposta
    resposta_t resposta;
    memset(&resposta, 0, sizeof(resposta_t));
    read(fdIn, &resposta.ret, sizeof(resposta.ret));

    if (resposta.ret == FALHOU)
    {
        info("Falha ao realizar pesquisa concorrente");
        close(fdIn);
        return;
    }
    read(fdIn, &resposta.pidCliente, sizeof(resposta.pidCliente));
    read(fdIn, &resposta.listar_t.tamamho, sizeof(resposta.listar_t.tamamho));

    fprintf(stdout, "Encontrados %lu documentos com a palavra '%s'\n",
            resposta.listar_t.tamamho, keyword);

    if (resposta.listar_t.tamamho > 0)
    {
        uint64_t *chaves = malloc(resposta.listar_t.tamamho * sizeof(uint64_t));
        size_t tamanhoTotal = resposta.listar_t.tamamho * sizeof(uint64_t);
        size_t bytes_read = 0;

        // isto foi feito porque as nossas keys sao do tipo uint_64, ou seja, se
        // nos tivermos uma base de dados com 8192 (2^13) entradas, ele nao
        // conseguia mandar todas as keys num so fifo pois o limite dos fifos
        // sao 65536 bytes, a solucao e' mandar tudo em blocos
        while (bytes_read < tamanhoTotal)
        {
            size_t remaining = tamanhoTotal - bytes_read;

            // tem o cast por causa de aritmetica de apontadores, se fosse um
            // apontador para um uint64_t, iria andar 8 bytes de cada vez, como
            // char so tem um byte, char* + x anda x * 1 bytes
            ssize_t result = read(fdIn, ((char *)chaves) + bytes_read, remaining);

            if (result <= 0)
            {
                char erro[100];
                sprintf(erro, "Erro ao ler do FIFO:");
                error(erro);
                break;
            }

            bytes_read += result;
        }
        printArray(chaves, resposta.listar_t.tamamho);
        free(chaves);
        chaves = NULL;
    }

    close(fdIn);
}

/**
 * Envia um pedido para encerrar o servidor
 *
 * Esta função envia um sinal ao servidor para terminar a sua execução de forma
 * controlada, fechando todos os recursos.
 *
 * @param pedido    Estrutura com informações do tipo de pedido e PID do cliente
 * @param fdOut     Descritor do FIFO para envio do pedido ao servidor
 * @param fifo_name Nome do FIFO para receber a confirmação
 */
void parar(pedido_t pedido, int fdOut, char *fifo_name)
{
    write(fdOut, &pedido, sizeof(pedido_t));
    close(fdOut);
    uint8_t xxx;
    int fdIn = open(fifo_name, O_RDONLY);
    read(fdIn, &xxx, sizeof(uint8_t));
    close(fdIn);
}

/**
 * Função principal do cliente
 *
 * Processa os argumentos da linha de comandos, cria o FIFO para comunicação,
 * determina o tipo de operação a realizar e invoca a função correspondente.
 *
 * @param argc Número de argumentos da linha de comandos
 * @param argv Array com os argumentos da linha de comandos
 *
 * @return 0 em caso de sucesso, 1 em caso de erro
 *
 * @note O cliente verifica a existência do servidor antes de realizar operações
 * @note Todos os FIFOs criados são removidos antes do término do programa
 */
int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        char msg[BUFSIZ];
        sprintf(msg, "Entrada invalida:\nPara adicionar uma entrada na base de dados: dclient -a 'title' 'authors' 'year' 'path'\nPara consultar uma entrada na base de dados: dclient -c 'key'\nPara apagar uma entrada na base de dados: dclient -d 'key'\nPara devolver o numero de linhas onde se encontra uma 'keyword' de uma determinada entrada: dclient -l 'key' 'keyword'\nPara listar as entradas com uma determinada keyword: dclient -s 'keyword'\nPara fechar o servidor: dclient -f\n");
        write(STDOUT_FILENO, msg, strlen(msg));
        return 0;
    }
    if (!strcmp("help", argv[1]))
    {
        char msg[BUFSIZ];
        sprintf(msg, "Para adicionar uma entrada na base de dados: dclient -a 'title' 'authors' 'year' 'path'\nPara consultar uma entrada na base de dados: dclient -c 'key'\nPara apagar uma entrada na base de dados: dclient -d 'key'\nPara devolver o numero de linhas onde se encontra uma 'keyword' de uma determinada entrada: dclient -l 'key' 'keyword'\nPara listar as entradas com uma determinada keyword: dclient -s 'keyword'\nPara fechar o servidor: dclient -f\n");
        write(STDOUT_FILENO, msg, strlen(msg));
        return 0;
    }
    int fdOut = open(FIFO_PARTILHADO, O_WRONLY);

    if (fdOut == -1)
    {
        error("Erro ao abrir o fifoPartilhado");
        return 1;
    }
    pid_t pidCliente = getpid();
    char fifo_name[100];
    sprintf(fifo_name, FIFO_CLIENTE, pidCliente);
    int res = mkfifo(fifo_name, 0666);
    if (res == -1)
    {
        perror("Cliente Erro ao criar o fifo");
    }
    const char *op = argv[1];
    pedido_t pedido;
    pedido.pidCliente = pidCliente;

    if (!strncmp(op, "-a", 2))
    {
        if (argc < 6)
        {
            char msg[BUFSIZ];
            sprintf(msg, "Argumentos insuficientes, correr './dclient help' para informacao\n");
            write(STDOUT_FILENO, msg, strlen(msg));
            unlink(fifo_name);
            close(fdOut);
            return 0;
        }
        // adicao
        pedido.op = ADICIONAR;
        adicionar(pedido, argv, fdOut, fifo_name);
    }
    else if (!strncmp(op, "-d", 2))
    {
        if (argc < 3)
        {
            char msg[BUFSIZ];
            sprintf(msg, "Argumentos insuficientes, correr './dclient help' para informacao\n");
            write(STDOUT_FILENO, msg, strlen(msg));
            unlink(fifo_name);
            close(fdOut);
            return 0;
        }
        pedido.op = APAGAR;
        apagar(pedido, argv, fdOut, fifo_name);
    }
    else if (!strncmp(op, "-cache", 6))
    {
        pedido.op = IMPRIMIR_CACHE;
        write(fdOut, &pedido, sizeof(pedido_t));
    }
    else if (!strncmp(op, "-c", 2))
    {
        if (argc < 3)
        {
            char msg[BUFSIZ];
            sprintf(msg, "Argumentos insuficientes, correr './dclient help' para informacao\n");
            write(STDOUT_FILENO, msg, strlen(msg));
            unlink(fifo_name);
            close(fdOut);
            return 0;
        }
        pedido.op = CONSULTAR;
        consultar(pedido, argv, fdOut, fifo_name);
    }
    else if (!strncmp(op, "-l", 2))
    {
        if (argc < 4)
        {
            char msg[BUFSIZ];
            sprintf(msg, "Argumentos insuficientes, correr './dclient help' para informacao\n");
            write(STDOUT_FILENO, msg, strlen(msg));
            unlink(fifo_name);
            close(fdOut);
            return 0;
        }
        pedido.op = PROCURAR;
        procurar(pedido, argv, fdOut, fifo_name);
    }
    else if (!strncmp(op, "-s", 2))
    {
        if (argc < 3)
        {
            char msg[BUFSIZ];
            sprintf(msg, "Argumentos insuficientes, correr './dclient help' para informacao\n");
            write(STDOUT_FILENO, msg, strlen(msg));
            unlink(fifo_name);
            close(fdOut);
            return 0;
        }
        pedido.op = LISTAR;
        listar(pedido, argv, fdOut, fifo_name, argc);
    }
    else if (!strncmp(op, "-f", 2))
    {
        pedido.op = PARAR;
        parar(pedido, fdOut, fifo_name);
    }
    else
    {
        char msg[BUFSIZ];
        sprintf(msg, "Entrada invalida:\nPara adicionar uma entrada na base de dados: dclient -a 'title' 'authors' 'year' 'path'\nPara consultar uma entrada na base de dados: dclient -c 'key'\nPara apagar uma entrada na base de dados: dclient -d 'key'\nPara devolver o numero de linhas onde se encontra uma 'keyword' de uma determinada entrada: dclient -l 'key' 'keyword'\nPara listar as entradas com uma determinada keyword: dclient -s 'keyword'\nPara fechar o servidor: dclient -f\n");
        write(STDOUT_FILENO, msg, strlen(msg));
        unlink(fifo_name);
        return 0;
    }
    unlink(fifo_name);
    return 0;
}