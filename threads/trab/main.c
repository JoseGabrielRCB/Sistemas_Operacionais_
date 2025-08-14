#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>

#define MAX_THREADS 10000

// Variaveis globias
int *vet;
int soma;
// pthread_mutex_t lock;

void ERRO(const char forma[]);
int *ler_arquivo_bin(const char *filename, size_t *count);
/* declaracoes de funcoes*/
void *soma_thread(void *param);

/* Estrutura de parametros para a thread*/
typedef struct base_thread
{
    int quant_exec,
        local;
} base_thread;

/*Mensagem de erro personalinzavel*/
void ERRO(const char forma[])
{
    printf("Erro %s\n", forma);
    // system("pause");
}

/* Leitura de arq bin, vet um vetor para a alocar a memoria
 *count = 0 , para garantir que o vetor volte zerado
 */
int *ler_arquivo_bin(const char *filename, size_t *count)
{
    FILE *fp = fopen(filename, "rb");
    if (!fp)
    {
        ERRO("abrir aquivo");
        *count = 0; // retorna vazio
        return NULL;
    }

    if (fseek(fp, 0, SEEK_END)) // aponta para valor final do vetor
    {

        ERRO("fim do arquivo");
        fclose(fp);
        *count = 0;
        return NULL;
    }

    int tam = ftell(fp) / sizeof(int); // retorna tamanho do arquivo/16, e calcula o numeor de numeros
    rewind(fp);

    int *buffer = malloc(tam * sizeof(int));
    if (!buffer)
    {
        ERRO("alocar memoria");
        *count = 0;
        fclose(fp);
        return NULL;
    }

    size_t read = fread(buffer, sizeof(int), tam, fp);
    if ((int)read != tam)
    {
        ERRO("leitura binario");
        *count = 0;
        free(buffer);
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    *count = tam;
    return buffer;
}

/* Funcao de soma de threads , soma localmente e depois adiciona na variavel global*/
void *soma_thread(void *param)
{
    base_thread *parameters = (base_thread *)param; // faz um casting para estrutur apra garantir o arquivo
    // printf("local = %d  quant_exc = %d\n", parameters->local, parameters->quant_exec);
    int *soma_local = malloc(sizeof(int));
    *soma_local = 0;
    for (int i = parameters->local; i < parameters->quant_exec; i++)
    {
        // printf("vet[%d] = %d\n", i, vet[i]);
        *soma_local += vet[i];
    }

    pthread_exit(soma_local);
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        printf("use: ./[executavel] [nome_arq] [quant_threads]\n");
        return -1;
    }

    if (atoi(argv[2]) <= 0)
    {
        printf("Valor de threads invalido\n");
        return -1;
    }

    size_t count; // thread identifier
    soma = 0;
    vet = ler_arquivo_bin(argv[1], &count);
    // define quantidade de threads e verifica o plus dela
    int quant_thread = atoi(argv[2]);
    if (((int)(count / atoi(argv[2]))) <= 0){
        quant_thread = count;
        printf("Numero de threads maior que vetor, thread mudadas para [%d]",
        (int)count);
    }
    /*No caso o numeor de thread seja maior que o nuemro de elementos, define pelo menos uma casa do vetor
    para cada thread e  define que seram apenas usadas o nuemro sde threads que seja  ==  o tamnho do vetor*/

    if( quant_thread > MAX_THREADS){
        printf("Numero de threas [%d] invalida, mudando para  maxima [%d]\n",
            quant_thread,MAX_THREADS);
        quant_thread = MAX_THREADS;
    }
    
    int total = count;
    int base = total / quant_thread,
        resto = total % quant_thread,
        inicio = 0;

    pthread_attr_t attr; // set os atributos da thread
    pthread_t tid[quant_thread];
    pthread_attr_init(&attr); // incia atributos da thread
    base_thread param[quant_thread];
    // printf("cont = %ld", count);

    // Quando a qauntida de threads e par causa um erro que  faz uma soma a menos
    //int quant_run= 0;
    for (int i = 0; i < quant_thread; i++)
    {
        /* Atualiza parametros para a tread*/
        param[i].local = inicio;
        param[i].quant_exec = inicio + base + (i < resto ? 1 : 0);
        inicio = param[i].quant_exec;
        if (pthread_create(&tid[i], &attr, soma_thread, (void *)&param[i]))
        {
            perror("Erro na criacao da thread:");
            exit(EXIT_FAILURE);
        };
      //  quant_run++;
    }
    void *ret;
    for (int i = 0; i < quant_thread; i++)
    {
        pthread_join(tid[i], &ret);
        soma += *(int *)ret;
        free(ret);
    }

    //free(tid);
   // free(param);

    printf("Valor da soma: %d\n\n", soma);

    return 0;
}