#include "utils.h"
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <math.h>
#include "cache.h"
uint64_t lastKey;

char info_buffer[1024];

/**
 * Cria um caminho completo combinando a diretoria base com o nome do arquivo
 *
 * Esta função recebe o nome de um arquivo e uma diretoria base, e constrói um
 * caminho completo para o arquivo. Se o nome do arquivo já começar com '/', a
 * diretoria será concatenado sem adicionar uma barra adicional.
 *
 * @param path   Nome do arquivo ou caminho relativo
 * @param folder Diretoria base onde os arquivos estão armazenados
 *
 * @return Pointer para uma string alocada dinamicamente contendo o caminho
 *         completo. DAR FREE AO RETORNO DISTO !!!!!!!
 *
 * @note O tamanho máximo do caminho resultante é limitado a PATH_SIZE +
 * TITLE_SIZE
 * @note Retorna NULL se não conseguir alocar memória
 */
char *criaFullPath(char *path, char *folder)
{
    char *fullPath = (char *)malloc(PATH_SIZE + TITLE_SIZE);
    if (!fullPath)
    {
        perror("malloc falhou");
        return NULL;
    }
    if (path[0] == '/')
    {
        snprintf(fullPath, PATH_SIZE + TITLE_SIZE, "%s%s", folder, path);
    }
    else
    {
        snprintf(fullPath, PATH_SIZE + TITLE_SIZE, "%s/%s", folder, path);
    }

    fullPath[PATH_SIZE + TITLE_SIZE - 1] = '\0';
    return fullPath;
}

/**
 * Verifica a existência de um documento no sistema de arquivos
 *
 * Esta função combina o nome do arquivo com a diretoria base para verificar se
 * o documento existe fisicamente no sistema de arquivos.
 *
 * @param path   Nome do arquivo para verificar
 * @param folder Diretoria base onde os arquivos estão armazenados
 *
 * @return Um valor inteiro: -1 em caso de erro (arquivo não encontrado), ou um
 *         valor não-negativo (descritor de arquivo) caso tenha sucesso em abrir
 *         o arquivo
 *
 * @note O descritor de arquivo é fechado antes do retorno da função
 */
int verificaDocumento(char *path, char *folder)
{
    char *fullPath = criaFullPath(path, folder);
    char msg[200];
    sprintf(msg, "Verificando existência do arquivo: %s", path);
    info(msg);
    int result = open(fullPath, O_RDONLY);
    if (result == -1)
    {
        sprintf(msg, "Arquivo não encontrado: %s", fullPath);
        info(msg);
    }
    free(fullPath);
    close(result);
    return result;
}

/**
 * Abre a base de dados para leitura e escrita
 *
 * Esta função abre o arquivo da base de dados localizado em
 * "../database/dados", criando o arquivo caso não exista.
 *
 * @return Um descritor de arquivo para a base de dados aberta
 */
int abreBaseDados()
{
    return open("../database/dados", O_CREAT | O_RDWR, 0666);
}

/**
 * Recupera e inicializa o último valor de chave na base de dados
 *
 * Esta função lê o primeiro valor da base de dados para recuperar a última
 * chave utilizada. Se a base de dados estiver vazia, inicializa com valor zero.
 *
 * @param fd Descritor de arquivo da base de dados aberta
 *
 * @return 0 em caso de sucesso, 1 em caso de erro
 */
int recuperaBaseDados(int fd)
{
    ssize_t bytesLidos = read(fd, &lastKey, sizeof(uint64_t));
    if (bytesLidos == 0)
    {
        uint64_t key = 0;
        write(fd, &key, sizeof(uint64_t));
        info("base de dados vazia");
    }
    else if (bytesLidos != sizeof(uint64_t))
    {
        return 1;
    }
    // key = lastKey;

    sprintf(info_buffer, MSG_RECUPERACAO_INDICE, lastKey);
    info(info_buffer);

    return 0;
}

/**
 * Atualiza o valor da última chave utilizada na base de dados
 *
 * Esta função escreve o novo valor da última chave utilizada no início da base
 * de dados.
 *
 * @param fdBaseDados Descritor de arquivo da base de dados
 * @param lastKey     Novo valor da última chave a ser registrado
 */
void atualizaLastKeyBaseDados(int fdBaseDados, uint64_t lastKey)
{
    lseek(fdBaseDados, 0, 0);
    write(fdBaseDados, &lastKey, sizeof(uint64_t));
}


/**
 * Insere um novo documento na base de dados
 *
 * Esta função verifica a existência do documento, cria uma nova entrada na base
 * de dados com uma chave única e atualiza o índice da última chave utilizada.
 *
 * @param fdBaseDados Descritor de arquivo da base de dados
 * @param entrada     Informações do documento a ser inserido
 * @param folder      Diretoria base onde os arquivos estão armazenados
 * @param resposta    Pointer para a estrutura de resposta a ser preenchida
 *
 * @return A chave do documento inserido ou a última chave em caso de falha
 */
uint64_t insereNovoDoc(int fdBaseDados, entrada_t entrada, char *folder, resposta_t *resposta)
{
    if (verificaDocumento(entrada.path, folder) == -1)
    {
        info("Esse ficheiro nao existe");
        resposta->ret = FALHOU;
        return lastKey;
    }
    index_t indexar;
    // indexar.tamanho = strlen(titulo) + strlen(autores) + sizeof(uint64_t) + strlen(path);
    indexar.tamanho = sizeof(index_t);
    indexar.estado = PREENCHIDO;
    indexar.key = ++lastKey;
    indexar.informacao = entrada;
    lseek(fdBaseDados, 0, SEEK_END);
    write(fdBaseDados, &indexar, sizeof(index_t));
    atualizaLastKeyBaseDados(fdBaseDados, lastKey);
    resposta->ret = SUCESSO;
    return lastKey;
}

/**
 * Busca um documento pelo valor da chave na base de dados
 *
 * Esta função percorre a base de dados procurando por um documento com a chave
 * especificada.
 * OBRIGATORIO DAR FREE AO RETORNO DISTO!
 *
 * @param fdBase Descritor de arquivo da base de dados
 * @param key    A chave do documento a ser buscado
 *
 * @return Pointer para uma estrutura index_t contendo os dados do documento,
 *         ou NULL se o documento não for encontrado
 *
 * @note O chamador DEVE liberar a memória retornada usando free() quando não
 *       for mais necessária
 */
index_t *lseekKey(int fdBase, uint64_t key)
{
    // index_t *cached_doc = encontraNaCache(key);
    // if (cached_doc)
    // {
    //     char msg[100];
    //     sprintf(msg, "Documento com key %lu encontrado na cache", key);
    //     info(msg);
    //     return cached_doc;
    // }
    lseek(fdBase, sizeof(uint64_t), SEEK_SET);
    index_t *buffer = (index_t *)malloc(sizeof(index_t));
    buffer->key = __INTMAX_MAX__;
    int encontrou = 0;
    // ssize_t ret = sizeof(uint64_t);
    while (!encontrou && (read(fdBase, buffer, sizeof(index_t))) > 0)
    {
        // ret += buffer->tamanho;
        if (buffer->estado == DEL)
            ;
        else if (buffer->key == key)
        {
            encontrou = 1;
            // adicionaCache(buffer);
        }
    }

    if (!encontrou)
    {
        free(buffer);
        return NULL;
    }
    return buffer;
}

/**
 * Busca um documento pela chave e retorna suas informações
 *
 * Esta função procura um documento, primeiro na cache e depois na base de
 * dados, e preenche a estrutura de resposta com os dados encontrados.
 *
 * @param fd          Descritor de arquivo da base de dados
 * @param key         A chave do documento a ser consultado
 * @param pipeCliente Descritor de arquivo para enviar a resposta ao cliente
 * @param resposta    Pointer para a estrutura de resposta a ser preenchida
 */
void procuraPorKey(int fd, uint64_t key, int pipeCliente, resposta_t *resposta)
{
    index_t *segmento = encontraNaCache(key);
    if (segmento)
    {
        char msg[100];
        sprintf(msg, "Documento com key %lu encontrado na cache", key);
        info(msg);
    }
    else
    {
        segmento = lseekKey(fd, key);
    }
    if (!segmento)
    {
        const char *msg = "Esse documento nao se encontra na base de dados";
        resposta->ret = FALHOU;
        info(msg);
        write(pipeCliente, resposta, sizeof(resposta_t));
        return;
    }
    // foi preciso isto da len porque no cliente estava a ser imprimido com lixo
    size_t len;

    len = strlen(segmento->informacao.authors);
    strncpy(resposta->consultar.authors, segmento->informacao.authors, AUTHORS_SIZE - 1);
    resposta->consultar.authors[len < AUTHORS_SIZE ? len : AUTHORS_SIZE - 1] = '\0';

    len = strlen(segmento->informacao.title);
    strncpy(resposta->consultar.title, segmento->informacao.title, TITLE_SIZE - 1);
    resposta->consultar.title[len < TITLE_SIZE ? len : TITLE_SIZE - 1] = '\0';

    len = strlen(segmento->informacao.path);
    strncpy(resposta->consultar.path, segmento->informacao.path, PATH_SIZE - 1);
    resposta->consultar.path[len < PATH_SIZE ? len : PATH_SIZE - 1] = '\0';

    resposta->consultar.year = segmento->informacao.year;
    resposta->ret = SUCESSO;
    free(segmento);
    segmento = NULL;
}

/**
 * Conta o número de linhas que contêm uma palavra-chave em um arquivo
 *
 * Esta função utiliza uma combinação de grep e wc através de pipes para contar
 * quantas linhas em um arquivo contêm a palavra-chave especificada.
 *
 * @param path    Caminho do arquivo a ser pesquisado
 * @param keyword Palavra-chave a ser procurada
 * @param folder  Diretoria base para resolver o caminho completo
 *
 * @return O número de linhas que contêm a palavra-chave, ou -1 em caso de erro
 */
int contaLinhas(char *path, char *keyword, char *folder)
{
    int pipeWc2Pai[2];
    pipe(pipeWc2Pai);
    int pipeGrep2Wc[2];
    pipe(pipeGrep2Wc);
    char fullPath[PATH_SIZE + TITLE_SIZE];
    if (path[0] == '/')
    {
        strncpy(fullPath, path, sizeof(fullPath) - 1);
    }
    else
    {
        snprintf(fullPath, sizeof(fullPath), "%s/%s", folder, path);
    }
    fullPath[sizeof(fullPath) - 1] = '\0';
    pid_t pidGrep = fork();
    int fdArquivo = open(fullPath, O_RDONLY);
    switch (pidGrep)
    {
    case -1:
        error("o fork falhou");
        close(fdArquivo);
        break;
    case 0:
        /* filho */
        close(pipeGrep2Wc[0]);
        close(STDOUT_FILENO);
        dup2(pipeGrep2Wc[1], STDOUT_FILENO);
        close(STDIN_FILENO);
        dup2(fdArquivo, STDIN_FILENO);
        execlp("grep", "grep", keyword, NULL);
        error("execlp falhou");
        _exit(1);
        break;
    default:
        // pai
        close(pipeGrep2Wc[1]);
        close(fdArquivo);
        break;
    }

    pid_t pidWc = fork();
    switch (pidWc)
    {
    case -1:
        error("fork wc falhou");
        return -1;
        break;
    case 0:
        /* filho */
        close(pipeWc2Pai[0]);
        close(STDOUT_FILENO);
        dup2(pipeWc2Pai[1], STDOUT_FILENO);
        close(STDIN_FILENO);
        dup2(pipeGrep2Wc[0], STDIN_FILENO);
        execlp("wc", "wc", "-l", NULL);
        error("wc falhou");
        _exit(1);
        break;

    default:
        close(pipeWc2Pai[1]);
        close(pipeGrep2Wc[0]);
        break;
    }

    char ret[20];
    memset(ret, 0, sizeof(ret));
    read(pipeWc2Pai[0], ret, sizeof(ret));
    close(pipeWc2Pai[0]);
    waitpid(pidGrep, NULL, 0);
    waitpid(pidWc, NULL, 0);
    return atoi(ret);
}

/**
 * Busca ocorrências de uma palavra-chave em um documento específico
 *
 * Esta função procura um documento pelo ID e conta quantas linhas contêm a
 * palavra-chave especificada.
 *
 * @param key            ID do documento a ser pesquisado
 * @param keyword        Palavra-chave a ser procurada
 * @param folder         Diretoria base onde os arquivos estão armazenados
 * @param paraPorNaCache Estrutura para armazenar o documento na cache
 *
 * @return O número de linhas que contêm a palavra-chave, ou -1 em caso de erro
 */
int procuraLinhasKeyWord(uint64_t key, char *keyword, char *folder, index_t *paraPorNaCache)
{
    int fd_base = abreBaseDados();
    index_t *buffer = encontraNaCache(key);
    if (buffer)
    {
        info("Documento encontrado na cache");
    }
    else
        buffer = lseekKey(fd_base, key);
    if (!buffer)
    {
        warn("Documento nao se encontra na base de dados");
        close(fd_base);
        return -1;
    }
    int res = contaLinhas(buffer->informacao.path, keyword, folder);
    close(fd_base);
    memcpy(paraPorNaCache, buffer, sizeof(index_t));
    free(buffer);
    buffer = NULL;
    return res;
}
/**
 * Remove um documento da base de dados (marcando-o como excluído)
 *
 * Esta função marca um documento como excluído na base de dados sem realmente
 * removê-lo fisicamente.
 *
 * @param key      ID do documento a ser removido
 * @param resposta Pointer para a estrutura de resposta a ser preenchida
 */
void deleteKey(uint64_t key, resposta_t *resposta)
{
    int fdBase = abreBaseDados();
    index_t buffer;
    int encontrou = 0;
    lseek(fdBase, sizeof(uint64_t), SEEK_SET);
    // o encontrou vem primeiro para nao ler e n avancar o pointer
    while (!encontrou && (read(fdBase, &buffer, sizeof(index_t))) > 0)
    {
        if (buffer.estado == DEL)
            continue;
        else if (buffer.key == key)
        {
            encontrou = 1;
        }
    }
    if (!encontrou)
    {
        char *msg = "Esse documento nao se encontra na base de dados";
        resposta->ret = FALHOU;
        info(msg);
        close(fdBase);
        // write(pipeCliente, msg, strlen(msg));
        return;
    }
    lseek(fdBase, (-(sizeof(index_t))), SEEK_CUR);
    buffer.estado = DEL;
    ssize_t bytes_escritos = write(fdBase, &buffer, sizeof(index_t));
    close(fdBase);

    if (bytes_escritos != sizeof(index_t))
    {
        resposta->ret = FALHOU;
        info("Erro ao escrever na base de dados");
        return;
    }
    // removerDaCache(key);
    resposta->ret = SUCESSO;
}

/**
 * Busca documentos que contêm uma palavra-chave em um intervalo específico
 *
 * Esta função examina uma porção dos documentos na base de dados e retorna os
 * IDs dos que contêm a palavra-chave especificada.
 *
 * @param quantidadeDeArquivos Número de arquivos a serem examinados
 * @param keyword              Palavra-chave a ser procurada
 * @param offset               Posição inicial na base de dados
 * @param tamanho              Ponteiro para armazenar o número de resultados
 * @param folder               Diretoria base dos arquivos
 *
 * @return Vetor de IDs dos documentos encontrados
 *
 * @note O chamador DEVE liberar a memória retornada usando free()
 */
uint64_t *procurarKeys(int quantidadeDeArquivos, char *keyword, int offset, int *tamanho, char *folder)
{
    int fdBase = abreBaseDados();
    index_t buf;
    lseek(fdBase, sizeof(uint64_t), SEEK_SET);
    lseek(fdBase, sizeof(index_t) * offset, SEEK_CUR);
    uint64_t *res = (uint64_t *)malloc(sizeof(uint64_t) * quantidadeDeArquivos);
    int indice = 0;
    for (int j = 0; j < quantidadeDeArquivos; j++)
    {
        ssize_t bytes_lidos;
        if ((bytes_lidos = read(fdBase, &buf, sizeof(index_t))) <= 0)
        {
            break; // Fim do arquivo
        }
        if (bytes_lidos != sizeof(index_t))
        {
            error("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");
            free(res);
            res = NULL;
            indice = 0;
            break;
        }
        else if (buf.estado != DEL)
        {
            int temp = contaLinhas(buf.informacao.path, keyword, folder);
            if (temp > 0)
            {
                res[indice] = buf.key;
                indice++;
            }
        }
    }
    close(fdBase);
    *tamanho = indice;
    return res;
}

/**
 * Lista todos os documentos que contêm uma palavra-chave usando processamento
 * paralelo
 *
 * Esta função distribui a busca entre múltiplos processos para melhorar o
 * desempenho em bases de dados grandes.
 *
 * @param keyword    Palavra-chave a ser procurada
 * @param nProcessos Número de processos paralelos a serem criados
 * @param resposta   Pointer para a estrutura de resposta a ser preenchida
 * @param folder     Diretoria base onde os arquivos estão armazenados
 */
void listarKeys(char *keyword, int nProcessos, resposta_t *resposta, char *folder)
{
    int fdBase = abreBaseDados();
    uint64_t nEntradas;
    read(fdBase, &nEntradas, sizeof(uint64_t));
    close(fdBase);
    if (nEntradas == 0)
    {
        resposta->ret = SUCESSO;
        resposta->listar_t.tamamho = 0;
        resposta->listar_t.chaves = NULL;
        return;
    }
    if (nProcessos <= 0)
        nProcessos = 1;
    if ((uint64_t)nProcessos > nEntradas)
    {
        info("Numero de processos maior do que entradas");
        nProcessos = nEntradas;
    }
    uint64_t quantidadeDocs = (nEntradas + nProcessos - 1) / nProcessos;
    int pipes[nProcessos][2];

    for (int i = 0; i < nProcessos; i++)
    {
        if (pipe(pipes[i]) == -1)
        {
            error("criar os pipes falhou");
            for (int j = 0; j < i; j++)
            {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }
            resposta->ret = FALHOU;
            return;
        }
    }

    for (int i = 0; i < nProcessos; i++)
    {
        pid_t pid = fork();
        if (pid == -1)
        {
            // Erro ao criar processo
            for (int j = 0; j < nProcessos; j++)
            {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }
            resposta->ret = FALHOU;
            return;
        }
        if (pid == 0)
        {
            // Processo filho

            // Fechar todos os pipes desnecessários
            for (int j = 0; j < nProcessos; j++)
            {
                if (j != i)
                {
                    close(pipes[j][0]);
                    close(pipes[j][1]);
                }
            }
            close(pipes[i][0]);

            int offset = i * quantidadeDocs;
            int count = (i == nProcessos - 1) ? (nEntradas - offset) : quantidadeDocs;

            int tamanho;
            uint64_t *results = procurarKeys(count, keyword, offset, &tamanho, folder);

            write(pipes[i][1], &tamanho, sizeof(int));
            if (tamanho > 0)
            {
                write(pipes[i][1], results, tamanho * sizeof(uint64_t));
                free(results);
            }

            close(pipes[i][1]);
            _exit(i);
        }
        else
        {
            // pai
            char msg[30];
            sprintf(msg, "filho %d criado", i);
            info(msg);
        }
    }
    int tamanhoTotal = 0;
    uint64_t *res = NULL;
    for (int i = 0; i < nProcessos; i++)
    {
        int status;
        wait(&status);
        if (!WIFEXITED(status))
        {
            char msg[50];
            sprintf(msg, "O processo numero %d nao saiu corretamente\n", WEXITSTATUS(status));
            error(msg);
            resposta->listar_t.chaves = NULL;
            resposta->ret = FALHOU;
            return;
        }

        close(pipes[i][1]);

        int size;
        read(pipes[i][0], &size, sizeof(int));

        if (size > 0)
        {
            uint64_t *tempResults = malloc(size * sizeof(uint64_t));
            read(pipes[i][0], tempResults, size * sizeof(uint64_t));
            res = realloc(res, (tamanhoTotal + size) * sizeof(uint64_t));
            memcpy(res + tamanhoTotal, tempResults, size * sizeof(uint64_t));
            tamanhoTotal += size;

            free(tempResults);
        }

        close(pipes[i][0]);
    }
    resposta->ret = SUCESSO;
    resposta->listar_t.tamamho = tamanhoTotal;
    resposta->listar_t.chaves = res;
}
