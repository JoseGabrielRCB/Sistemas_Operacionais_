#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h>    // O_RDWR, O_CREAT
#include <sys/stat.h> // S_IRUSR, S_IWUSR
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h> // Para wait()

#define MAX_PROCESS 100
#define RED     "\033[91m" // teste de cores no terminal
#define GREEN   "\033[92m"
#define CYAN    "\033[96m"
#define RESET   "\033[0m"

/* Struct de parametros, poderiamos passar separamente mas 
acredito que assim seja mais facil de controlar os valores ja
que se trata de algo constante e simples*/ 
typedef struct processos
{
    int quant_exc,
        posi,
        *vet;
} processos;


/*Sistema de leitrua de binairo, le o arquivo para uma struct stat e captura o tamnho do arquivo
salva esse valor em size e aloca a memoria de array via mmap e  salva os valores do arquivo no array*/
void Leitura_Bin(char *filename, int *size, int **array)
{
    
    struct stat fileStat; // estrutura para pegarmos o size
    FILE *fp = fopen(filename, "rb");

    if (fp)
    {
        int file_descript = fileno(fp); // carrega o arquivo para file_descript
        fstat(file_descript, &fileStat);
        *size = fileStat.st_size / sizeof(int); // calcula size baseado em int
        *array = mmap(NULL, *size *sizeof(int), PROT_READ | PROT_WRITE,
                      MAP_SHARED | MAP_ANONYMOUS, -1, 0); // aloca memoria com size*sizeof(int), assim calcula o tamanho nescessario
        if (array == MAP_FAILED)
        {
            perror(RED "Erro de alocacao de memoria\n");
            munmap(array,sizeof(int));
            fclose(fp);
            exit(EXIT_FAILURE);
        }
        if (fread(*array, sizeof(int), *size, fp) != *size )
        {
            perror("Erro de leitura para o vetor\n");
            exit(EXIT_FAILURE);
        }

        fclose(fp);
        return;
    }
    printf(RED "Erro de Leitura: [%s]\n", filename);
    exit(EXIT_FAILURE);
}


/* Funcao de soma  usando processos, recebe uma struct de parametros e um ponteiro de soma
faz a soma subdivida e salva localmente e depois envia para um vetor soma, que guarda sua soma
de forma compartilhada*/
void Soma_Processos(processos *param,int index, int *soma)
{
    int soma_local =0;
    for (int i = param->posi; i < param->quant_exc; i++)
        soma_local += param->vet[i]; // soma localmente
    soma[index] = soma_local;    // transfere o valor para memoria compartilhada
}

int main(int argc, char *argv[])
{

    if (argc != 3)
    {
        printf(RED "Erro de argumentos : make run [nome_arq] [nomumero_processos]\n");
        return -1;
    }

    if (atoi(argv[2]) <= 0)
    {
        printf(RED "Numero de processos [%d] invalidos\n", atoi(argv[2]));
        return -1;
    }
    int quant_process = atoi(argv[2]);
    int tam = 0,
        *vet;
    Leitura_Bin(argv[1], &tam, &vet);
   //  for (int i = 0; i < tam; i++)
    //  printf("%d \n", vet[i]);

    int pid_id = 0,
        div = tam / quant_process;
;
    if (div <= 0)
    {
        printf(GREEN "Valor de processos [%d], e superior ao numero de elementos[%d], mudando numero de processos para [%d]\n",
             quant_process, tam, tam);
        quant_process = tam;
        div = 1;
    }
    int *soma = mmap(NULL, quant_process*sizeof(int), PROT_READ | PROT_WRITE,
             MAP_SHARED | MAP_ANONYMOUS, -1, 0);


    processos *proc = (processos*)malloc(quant_process*sizeof(processos)); // cria alocao de memoria para a struct
    if(!proc){
        perror(RED "Erro de alocacao de memoria da struct: ");
        exit(EXIT_FAILURE);
    }
    
    //proc.soma = &soma;
    int inicio =0,
        resto = tam%quant_process,
        in_process = 0;

    //printf("quant_process: %d\n",quant_process);

    for (int i = 0; i < quant_process; i++)
    {
        while (in_process >= MAX_PROCESS)
        {
            wait(NULL);
            in_process--;
        }
        
        proc[i].vet = vet;
        proc[i].posi = inicio;
        proc[i].quant_exc = div +inicio + (i < resto ?1:0); 
        inicio = proc[i].quant_exc;
        pid_id = fork();
        if (pid_id < 0)
        {
            perror("Erro no fork\n");
            exit(EXIT_FAILURE);
        }
        else if (pid_id == 0)
        {
            Soma_Processos(&proc[i],i,soma);
            exit(0);
        }else{
            in_process++;
        }
    }

    for (int i = 0; i < quant_process; i++)
        wait(NULL);

    int soma_final = 0;
    for (int i = 0; i < quant_process; i++)
        soma_final +=  soma[i];
    printf("Soma final : %d\n",soma_final);

    return 0;
}