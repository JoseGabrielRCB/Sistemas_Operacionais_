#include <stdio.h>      // Entrada e saída padrão
#include <stdlib.h>     // Funções utilitárias, conversão de números, memória
#include <string.h>     // Funções de manipulação de strings
#include <unistd.h>     // Funções POSIX, como fork, exec, etc.
#include <sys/types.h>  // Tipos de dados como pid_t
#include <sys/wait.h>   // Funções para esperar processos
#include <dirent.h>     // Para leitura de diretórios
#include <signal.h>     // Manipulação de sinais
#include <ctype.h>      // Funções para verificar caracteres
#include <sys/stat.h>   // Manipulação de informações de arquivos
#include <fcntl.h>      // Controle de arquivos
#include <limits.h>     // Constantes como PATH_MAX

// Define os limites para o número de argumentos, linhas de entrada e processos
#define MAX_ARGS 64
#define MAX_LINE 1024
#define MAX_PROCS 1024

// Estrutura para armazenar informações de processo
struct proc_info
{
    pid_t pid;               // PID do processo
    pid_t ppid;              // PID do processo pai
    char name[PATH_MAX];      // Nome do processo
};

// Função para verificar se uma string representa apenas números
int is_number(const char *s)
{
    for (; *s; s++)
    {
        if (!isdigit((unsigned char)*s))
        {
            return 0; // Se encontrar algo que nao é digito, retorna 0
        }
    }
    return 1; // Se todos forem digitos, retorna 1
}

// Função para coletar informações dos processos em /proc
int coleta_processos(struct proc_info *processos, int max)
{
    DIR *dir = opendir("/proc"); // Abre o diretorio /proc
    if (dir == NULL)
    {
        perror("opendir"); // Se nao conseguir abrir, mostra erro
        return -1;
    }

    struct dirent *entra; // Estrutura para ler entradas do diretório
    int count = 0;        // Contador de processos encontrados

    while ((entra = readdir(dir)) != NULL)
    {
        if (entra->d_type != DT_DIR)
            continue; // Ignora se não for diretório

        char *name = entra->d_name;
        if (!is_number(name))
            continue; // Ignora diretórios que não são numéricos (não são PIDs)

        char caminho[PATH_MAX];
        snprintf(caminho, sizeof(caminho), "/proc/%s/stat", name); // Monta caminho para o arquivo stat do processo

        FILE *fp = fopen(caminho, "r");
        if (fp == NULL)
            continue; // Se nao conseguir abrir o arquivo, pula

        char linha[1024];
        if (fgets(linha, sizeof(linha), fp) == NULL)
        {
            fclose(fp);
            continue; // Se não conseguir ler, fecha e continua
        }

        // Localiza nome do processo entre parênteses
        char *Parente_Ini = strchr(linha, '(');
        char *parente_fim = strrchr(linha, ')');
        if (Parente_Ini == NULL || parente_fim == NULL)
        {
            fclose(fp);
            continue; // Se nao encontrar, fecha e continua
        }

        *parente_fim = '\0'; // Encerra a string no fim do nome
        char *comm = Parente_Ini + 1; // Ponteiro para o nome do processo
        char *espaco = parente_fim + 1;

        pid_t pid = atoi(name); // Converte o nome do diretório para PID

        while (*espaco == ' ')
            espaco++; // Avança espaços em branco

        // Localiza estado final
        char *estado_final = strchr(espaco, ' ');
        if (estado_final == NULL)
        {
            fclose(fp);
            continue;
        }
        *estado_final = '\0';
        espaco = estado_final + 1;

        while (*espaco == ' ')
            espaco++; // Avança espaços novamente

        // Localiza PID do processo pai
        char *pid_fim = strchr(espaco, ' ');
        if (pid_fim == NULL)
        {
            fclose(fp);
            continue;
        }
        *pid_fim = '\0';
        pid_t ppid = atoi(espaco); // Converte o texto para PID do pai

        if (count < max)
        {
            processos[count].ppid = ppid;
            processos[count].pid = pid;
            strncpy(processos[count].name, comm, sizeof(processos[count].name) - 1);
            processos[count].name[sizeof(processos[count].name) - 1] = '\0'; // Garante fim da string
            count++;
        }

        fclose(fp);
    }

    closedir(dir); // Fecha o diretório
    return count; // Retorna número de processos encontrados
}

// Função recursiva para escrever filhos de um processo


void escreve_filho(pid_t ppid, int profundida, struct proc_info *processos, int count) {
    int filhos[MAX_PROCS];
    int num_filhos = 0;

    // Primeiro coleta os filhos
    for (int i = 0; i < count; i++) 
        if (processos[i].ppid == ppid) 
            filhos[num_filhos++] = i;
    // Agora imprime
    for (int i = 0; i < num_filhos; i++) {
        for (int j = 0; j < profundida - 1; j++)
            printf("│   "); // Coluna vertical
        if (i == num_filhos - 1)
            printf("└── "); // Último filho
        else
            printf("├── "); // Filhos intermediários
        printf("%s (%d)\n", processos[filhos[i]].name, processos[filhos[i]].pid);
        escreve_filho(processos[filhos[i]].pid, profundida + 1, processos, count);
    }
}

/*void escreve_filho(pid_t ppid, int profundo, struct proc_info *processos, int count)
{
    for (int i = 0; i < count; i++)
    {
        if (processos[i].ppid == ppid)
        {
            for (int j = 0; j < profundo; j++)
                printf("|   "); // Indenta de acordo com a profundidade
            printf("+-- [%s (%d)]\n", processos[i].name, processos[i].pid);
            escreve_filho(processos[i].pid, profundo + 1, processos, count); // Chama recursivamente para os filhos
        }
    }
}*/

// Função para comando "tree" que mostra a arvore de processos
void tree_comand(char **args)
{
    if (args[1] == NULL)
    {
        printf("Para usar: tree [PID]\n");
        return;
    }

    char *fim_ptr;
    pid_t raiz_pid = strtol(args[1], &fim_ptr, 10);
    if (*fim_ptr != '\0')
    {
        printf("PID INVALIDO: %s\n", args[1]);
        return;
    }

    struct proc_info processos[MAX_PROCS];
    int count = coleta_processos(processos, MAX_PROCS);
    if (count < 0)
        return;

    int found = 0;
    struct proc_info *raiz_processos = NULL;
    for (int i = 0; i < count; i++)
    {
        if (processos[i].pid == raiz_pid)
        {
            found = 1;
            raiz_processos = &processos[i];
            break;
        }
    }

    if (!found)
    {
        printf("Processo com PID[%d] especificado nao encontrado \n", raiz_pid);
        return;
    }

    printf("%s (%d)\n", raiz_processos->name, raiz_pid); // Mostra o processo raiz
    escreve_filho(raiz_pid, 1, processos, count); // Mostra filhos do processo
}

// Função que trata o sinal SIGCHLD para evitar processos zumbis
void finaliza_zumbi(int sig)
{
    (void)sig; // Evita warning de variável não usada
    while (waitpid(-1, NULL, WNOHANG) > 0); // Recolhe processos filhos terminados
}

// Função que separa a linha de entrada em argumentos
int verifica_linha(char *linha, char **args)
{
    int argc = 0;
    char *token = strtok(linha, " \t\n"); // Separa usando espaço, tabulação ou quebra de linha
    while (token != NULL && argc < MAX_ARGS - 1)
    {
        args[argc++] = token;
        token = strtok(NULL, " \t\n");
    }
    args[argc] = NULL;
    return argc; // Retorna número de argumentos
}

int main()
{
    char line[MAX_LINE];
    char *args[MAX_ARGS];
    int bg; // Flag para execução em background

    // Configura o sinal SIGCHLD para evitar processos zumbis
    signal(SIGCHLD, finaliza_zumbi);
    printf("Escreva exit para finalizar\n\n");

    // Loop principal do shell
    while (1)
    {
        printf("> "); 
        fflush(stdout);

        fgets(line, MAX_LINE, stdin); // le a linha de comando
        line[strlen(line)-1]= '\0'; // Remove a quebra de linha do final
        if (strcmp(line,"exit")==0) // finaliza programa com exit
        {
            printf("Finalizando o programa...\n");
            return 0;
        }
        
        // Remove quebra de linha novamente (Erro causado por problema de linha)
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n')
            line[--len] = '\0';

        // Verifica se o comando feito para rodar em background
        bg = 0;
        if (len > 0 && line[len - 1] == '&')
        {
            bg = 1; // Marca  background
            line[--len] = '\0'; // Remove '&'
            while (len > 0 && line[len - 1] == ' ')
                line[--len] = '\0'; // Remove espaços depois '&'
        }

        int argc = verifica_linha(line, args);
        
        if (argc - 1 > 5) // Limita numero de argumentos (máximo 5)
        {
            printf("ERRO NUMERO MAXIMO DE ARGUMENTOS : 5\n\n");
            continue;
        }
        if (argc == 0)
            continue; // Se nao houver comando, continua para proximo loop

        // Trata comando "tree"
        if (strcmp(args[0], "tree") == 0)
        {
            tree_comand(args);
        }
        else
        {
            pid_t pid = fork(); // Cria novo processo
            if (pid == 0)
            {
                // Processo filho: executa o comando
                execvp(args[0], args);
                perror("execvp"); // Se falhar
                exit(EXIT_FAILURE);
            }
            else if (pid < 0)
            {
                perror("fork"); // Erro ao criar processo
            }
            else
            {
                // Processo pai
                if (!bg)
                    waitpid(pid, NULL, 0); // Espera se for foreground
                else
                    printf("[%d] executando em background\n", pid); // Informa se for background
            }
        }
    }

    return 0;
}
