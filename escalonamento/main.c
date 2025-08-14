
// José Gabriel
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define MAX_PROCESSOS 100
#define MAX_PICOS 100
#define MAX_TAMANHO_LINHA 1024
#define MAX_ENTRADAS_GANTT 5000

// enum para os estados do processo
typedef enum
{
    NOVO,
    PRONTO,
    EXECUTANDO,
    ESPERANDO,
    TERMINADO
} EstadoProcesso;

// estrutura que representa o bloco de controle de processo (pcb)
typedef struct
{
    int pid;
    int prioridade;
    int tempo_submissao;
    int picos[MAX_PICOS];
    int num_picos;

    //  para controle do estado na simulacao
    int pico_atual;
    int tempo_cpu_restante;
    EstadoProcesso estado;
    int tempo_chegada_fila_prontos;
    int tempo_conclusao_es;

    //  para calculo de metricas de desempenho
    int tempo_espera;
    int tempo_retorno;
    int tempo_conclusao;
} Processo;

// estrutura para uma entrada no grafico de gantt
typedef struct
{
    int pid;
    int tempo_inicio;
    int tempo_fim;
} EntradaGantt;

// globais
Processo processos_iniciais[MAX_PROCESSOS];
int num_processos_iniciais = 0;
int quantum = 0;
int es_sequencial = 0;
int tempo_liberacao_es_global = 0;
FILE *arquivo_saida;

// declaracao de funcoes
void reiniciar_processos(Processo processos[]);
void executar_simulacao(const char *nome_algoritmo, void (*funcao_escalonador)(Processo[]));
void imprimir_saida_formatada(const char *nome_algoritmo, EntradaGantt gantt[], int num_entradas_gantt, Processo processos[], int tempo_total);
void escalonador_fcfs(Processo processos[]);
void escalonador_sjf(Processo processos[]);
void escalonador_srtf(Processo processos[]);
void escalonador_prioridade(Processo processos[]);
void escalonador_rr(Processo processos[]);
int buscar_fcfs(Processo processos[], int tempo);
int buscar_sjf(Processo processos[], int tempo);
int buscar_srtf(Processo processos[], int tempo);
int buscar_prioridade(Processo processos[], int tempo);
void simular(Processo processos[], const char *nome_algoritmo, int preemptivo, int usar_quantum, int (*buscar_proximo_processo)(Processo[], int));

// funcoes de escalonamento
void escalonador_fcfs(Processo processos[]) { simular(processos, "FCFS", 0, 0, buscar_fcfs); }
void escalonador_sjf(Processo processos[]) { simular(processos, "SJF", 0, 0, buscar_sjf); }
void escalonador_srtf(Processo processos[]) { simular(processos, "SRTF", 1, 0, buscar_srtf); }
void escalonador_prioridade(Processo processos[]) { simular(processos, "PRIORIDADE PREEMPTIVO", 1, 0, buscar_prioridade); }
void escalonador_rr(Processo processos[]) { simular(processos, "ROUND-ROBIN", 1, 1, buscar_fcfs); }

void reiniciar_processos(Processo processos[])
{
    for (int i = 0; i < num_processos_iniciais; i++)
    {
        processos[i] = processos_iniciais[i];
        processos[i].estado = NOVO;
        processos[i].pico_atual = 0;
        processos[i].tempo_cpu_restante = processos[i].num_picos > 0 ? processos[i].picos[0] : 0;
        processos[i].tempo_espera = 0;
        processos[i].tempo_retorno = 0;
        processos[i].tempo_conclusao = 0;
        processos[i].tempo_conclusao_es = 0;
        processos[i].tempo_chegada_fila_prontos = 0;
    }
}

void executar_simulacao(const char *nome_algoritmo, void (*funcao_escalonador)(Processo[]))
{
    Processo processos_atuais[MAX_PROCESSOS];
    reiniciar_processos(processos_atuais);
    tempo_liberacao_es_global = 0;
    funcao_escalonador(processos_atuais);
}

void simular(Processo processos[], const char *nome_algoritmo, int preemptivo, int usar_quantum, int (*buscar_proximo_processo)(Processo[], int))
{
    EntradaGantt gantt[MAX_ENTRADAS_GANTT];
    int num_entradas_gantt = 0;
    int tempo = 0;
    int num_processos_terminados = 0;
    int pid_executando = -1;
    int cronometro_quantum = 0;

    while (num_processos_terminados < num_processos_iniciais)
    {
        for (int i = 0; i < num_processos_iniciais; i++)
        {
            if (processos[i].estado == NOVO && processos[i].tempo_submissao <= tempo)
            {
                processos[i].estado = PRONTO;
                processos[i].tempo_chegada_fila_prontos = tempo;
            }
            if (processos[i].estado == ESPERANDO && tempo >= processos[i].tempo_conclusao_es)
            {
                processos[i].estado = PRONTO;
                processos[i].pico_atual++;
                processos[i].tempo_cpu_restante = processos[i].picos[processos[i].pico_atual];
                processos[i].tempo_chegada_fila_prontos = tempo;
            }
        }

        if (pid_executando != -1 && preemptivo && !usar_quantum)
        {
            int indice_proximo_processo = buscar_proximo_processo(processos, tempo);
            if (indice_proximo_processo != -1 && indice_proximo_processo != pid_executando)
            {
                processos[pid_executando].estado = PRONTO;
                processos[pid_executando].tempo_chegada_fila_prontos = tempo;
                gantt[num_entradas_gantt - 1].tempo_fim = tempo;
                pid_executando = -1;
            }
        }

        if (pid_executando == -1)
        {
            int indice_proximo_processo = buscar_proximo_processo(processos, tempo);
            if (indice_proximo_processo != -1)
            {
                pid_executando = indice_proximo_processo;
                processos[pid_executando].estado = EXECUTANDO;
                cronometro_quantum = 0;
                gantt[num_entradas_gantt].pid = pid_executando;
                gantt[num_entradas_gantt].tempo_inicio = tempo;
                num_entradas_gantt++;
            }
        }

        if (pid_executando != -1)
        {
            cronometro_quantum++;
            processos[pid_executando].tempo_cpu_restante--;

            if (processos[pid_executando].tempo_cpu_restante <= 0)
            {
                gantt[num_entradas_gantt - 1].tempo_fim = tempo + 1;
                processos[pid_executando].pico_atual++;

                if (processos[pid_executando].pico_atual >= processos[pid_executando].num_picos)
                {
                    processos[pid_executando].estado = TERMINADO;
                    processos[pid_executando].tempo_conclusao = tempo + 1;
                    num_processos_terminados++;
                }
                else
                {
                    processos[pid_executando].estado = ESPERANDO;
                    int duracao_pico_es = processos[pid_executando].picos[processos[pid_executando].pico_atual];
                    if (es_sequencial)
                    {
                        int tempo_inicio_es = (tempo + 1 > tempo_liberacao_es_global) ? (tempo + 1) : tempo_liberacao_es_global;
                        processos[pid_executando].tempo_conclusao_es = tempo_inicio_es + duracao_pico_es;
                        tempo_liberacao_es_global = processos[pid_executando].tempo_conclusao_es;
                    }
                    else
                    {
                        processos[pid_executando].tempo_conclusao_es = tempo + 1 + duracao_pico_es;
                    }
                }
                pid_executando = -1;
            }
            else if (usar_quantum && cronometro_quantum >= quantum)
            {
                gantt[num_entradas_gantt - 1].tempo_fim = tempo + 1;
                processos[pid_executando].estado = PRONTO;
                processos[pid_executando].tempo_chegada_fila_prontos = tempo + 1;
                pid_executando = -1;
            }
        }
        
        

        tempo++;
        if (tempo > 20000)
        {
            fprintf(stderr, "erro: simulacao excedeu o tempo limite. verifique loops infinitos.\n");
            break;
        }
    }
    imprimir_saida_formatada(nome_algoritmo, gantt, num_entradas_gantt, processos, tempo);
}

int buscar_fcfs(Processo processos[], int tempo)
{
    int indice_proximo_processo = -1;
    int chegada_mais_cedo = INT_MAX;
    for (int i = 0; i < num_processos_iniciais; i++)
    {
        if (processos[i].estado == PRONTO)
        {
            if (processos[i].tempo_chegada_fila_prontos < chegada_mais_cedo)
            {
                chegada_mais_cedo = processos[i].tempo_chegada_fila_prontos;
                indice_proximo_processo = i;
            }
            else if (processos[i].tempo_chegada_fila_prontos == chegada_mais_cedo)
            {
                if (indice_proximo_processo == -1 || processos[i].pid < processos[indice_proximo_processo].pid)
                {
                    indice_proximo_processo = i;
                }
            }
        }
    }
    return indice_proximo_processo;
}

int buscar_sjf(Processo processos[], int tempo)
{
    int indice_proximo_processo = -1;
    int menor_pico = INT_MAX;
    for (int i = 0; i < num_processos_iniciais; i++)
    {
        if (processos[i].estado == PRONTO)
        {
            int tempo_pico = processos[i].picos[processos[i].pico_atual];
            if (tempo_pico < menor_pico)
            {
                menor_pico = tempo_pico;
                indice_proximo_processo = i;
            }
            else if (tempo_pico == menor_pico)
            {
                if (indice_proximo_processo == -1 || processos[i].pid < processos[indice_proximo_processo].pid)
                {
                    indice_proximo_processo = i;
                }
            }
        }
    }
    return indice_proximo_processo;
}

int buscar_srtf(Processo processos[], int tempo)
{
    int indice_proximo_processo = -1;
    int menor_tempo_restante = INT_MAX;
    for (int i = 0; i < num_processos_iniciais; i++)
    {
        if (processos[i].estado == PRONTO || processos[i].estado == EXECUTANDO)
        {
            if (processos[i].tempo_cpu_restante < menor_tempo_restante)
            {
                menor_tempo_restante = processos[i].tempo_cpu_restante;
                indice_proximo_processo = i;
            }
            else if (processos[i].tempo_cpu_restante == menor_tempo_restante)
            {
                if (indice_proximo_processo == -1 || processos[i].pid < processos[indice_proximo_processo].pid)
                {
                    indice_proximo_processo = i;
                }
            }
        }
    }
    return indice_proximo_processo;
}

int buscar_prioridade(Processo processos[], int tempo)
{
    int indice_proximo_processo = -1;
    int maior_prioridade = -1;
    for (int i = 0; i < num_processos_iniciais; i++)
    {
        if (processos[i].estado == PRONTO)
        {
            if (processos[i].prioridade > maior_prioridade)
            {
                maior_prioridade = processos[i].prioridade;
                indice_proximo_processo = i;
            }
            else if (processos[i].prioridade == maior_prioridade)
            {
                if (indice_proximo_processo == -1 || processos[i].pid < processos[indice_proximo_processo].pid)
                {
                    indice_proximo_processo = i;
                }
            }
        }
    }
    return indice_proximo_processo;
}

void imprimir_saida_formatada(const char *nome_algoritmo, EntradaGantt gantt[], int num_entradas_gantt, Processo processos[], int tempo_total)
{
    fprintf(arquivo_saida, "===> %s", nome_algoritmo);
    if (strcmp(nome_algoritmo, "ROUND-ROBIN") == 0)
    {
        fprintf(arquivo_saida, " (q=%dms)", quantum);
    }
    fprintf(arquivo_saida, "\n\n");

    fprintf(arquivo_saida, "diagrama de gantt: ");
    if (num_entradas_gantt > 0)
    {
        EntradaGantt gantt_mesclado[MAX_ENTRADAS_GANTT];
        int num_entradas_mescladas = 0;

        if (num_entradas_gantt > 0)
        {
            gantt_mesclado[0] = gantt[0];
            num_entradas_mescladas = 1;
            for (int i = 1; i < num_entradas_gantt; i++)
            {
                if (gantt[i].pid == gantt_mesclado[num_entradas_mescladas - 1].pid && gantt[i].tempo_inicio == gantt_mesclado[num_entradas_mescladas - 1].tempo_fim)
                {
                    gantt_mesclado[num_entradas_mescladas - 1].tempo_fim = gantt[i].tempo_fim;
                }
                else
                {
                    gantt_mesclado[num_entradas_mescladas] = gantt[i];
                    num_entradas_mescladas++;
                }
            }
        }

        fprintf(arquivo_saida, "%d[", gantt_mesclado[0].tempo_inicio);
        int ultimo_tempo_fim = gantt_mesclado[0].tempo_inicio > 0 ? gantt_mesclado[0].tempo_inicio : 0;
        for (int i = 0; i < num_entradas_mescladas; i++)
        {
            if (i > 0)
                fprintf(arquivo_saida, "|");
            if (gantt_mesclado[i].tempo_inicio > ultimo_tempo_fim)
            {
                fprintf(arquivo_saida, "*** %d|", gantt_mesclado[i].tempo_inicio);
            }
            fprintf(arquivo_saida, "p%d %d", gantt_mesclado[i].pid + 1, gantt_mesclado[i].tempo_fim);
            ultimo_tempo_fim = gantt_mesclado[i].tempo_fim;
        }
    }
    fprintf(arquivo_saida, "]\n");

    double tempo_total_espera = 0;
    double tempo_total_retorno = 0;
    long tempo_total_cpu_ocupada = 0;

    for (int i = 0; i < num_entradas_gantt; i++)
    {
        tempo_total_cpu_ocupada += (gantt[i].tempo_fim - gantt[i].tempo_inicio);
    }

    // calcula as metricas finais
    for (int i = 0; i < num_processos_iniciais; i++)
    {
        processos[i].tempo_retorno = processos[i].tempo_conclusao - processos[i].tempo_submissao;

        //  tempo de CPU e E/S para o processo 
        int tempo_total_cpu_processo = 0;
        int tempo_total_es_processo = 0;
        for (int j = 0; j < processos[i].num_picos; j++)
        {
            if (j % 2 == 0) // picos de CPU sao pares 
            {
                tempo_total_cpu_processo += processos[i].picos[j];
            }
            else // picos de E/S sao impares
            {
                tempo_total_es_processo += processos[i].picos[j];
            }
        }
        
        //  tempo de espera 
        processos[i].tempo_espera = processos[i].tempo_retorno - tempo_total_cpu_processo - tempo_total_es_processo;

        tempo_total_espera += processos[i].tempo_espera;
        tempo_total_retorno += processos[i].tempo_retorno;
    }

    double utilizacao_cpu = (tempo_total > 0) ? ((double)tempo_total_cpu_ocupada / tempo_total) * 100.0 : 0;
    double vazao = (tempo_total > 0) ? ((double)num_processos_iniciais / (tempo_total / 1000.0)) : 0;

    fprintf(arquivo_saida, "utilizacao da cpu: %.3f%%\n", utilizacao_cpu);
    fprintf(arquivo_saida, "throughput: %.3f processos/segundo\n\n", vazao);

    fprintf(arquivo_saida, "tempo de espera:\n");
    for (int i = 0; i < num_processos_iniciais; i++)
    {
        fprintf(arquivo_saida, "--> p%d: %d ms\n", processos[i].pid + 1, processos[i].tempo_espera);
    }
    fprintf(arquivo_saida, "---> tempo de espera medio: %.3f ms\n\n", tempo_total_espera / num_processos_iniciais);

    fprintf(arquivo_saida, "tempo de turnaround:\n");
    for (int i = 0; i < num_processos_iniciais; i++)
    {
        fprintf(arquivo_saida, "-->p%d: %d ms\n", processos[i].pid + 1, processos[i].tempo_retorno);
    }
    fprintf(arquivo_saida, "---> tempo de turnaround medio: %.3f ms\n", tempo_total_retorno / num_processos_iniciais);
    fprintf(arquivo_saida, "\n------------------------------------------------------------------------------\n\n");
}




int main(int argc, char *argv[])
{
    if (argc < 3)
    {
        fprintf(stderr, "uso: %s <arquivo_de_entrada> <quantum> [-seq]\n", argv[0]);
        return 1;
    }

    const char *nome_arquivo_entrada = argv[1];
    quantum = atoi(argv[2]);
  
    if (argc > 3 && strcmp(argv[3], "-seq") == 0)
    {
        es_sequencial = 1;
    }

    FILE *arquivo_entrada = fopen(nome_arquivo_entrada, "r");
    if (!arquivo_entrada)
    {
        perror("erro ao abrir arquivo de entrada");
        return 1;
    }

    char linha[MAX_TAMANHO_LINHA];
    int contador_id = 0;
    while (fgets(linha, sizeof(linha), arquivo_entrada) && num_processos_iniciais < MAX_PROCESSOS)
    {
        Processo *p = &processos_iniciais[num_processos_iniciais];
        p->pid = contador_id++;
        char *token = strtok(linha, " \t\n");
        if (token == NULL)
            continue;
        p->prioridade = atoi(token);
        token = strtok(NULL, " \t\n");
        p->tempo_submissao = atoi(token);
        p->num_picos = 0;
        while ((token = strtok(NULL, " \t\n")) != NULL)
        {
            p->picos[p->num_picos++] = atoi(token);
        }
        num_processos_iniciais++;
    }
    fclose(arquivo_entrada);

    char nome_arquivo_saida[256];
    snprintf(nome_arquivo_saida, sizeof(nome_arquivo_saida), "%s.out", nome_arquivo_entrada);
    arquivo_saida = fopen(nome_arquivo_saida, "w");
    if (!arquivo_saida)
    {
        perror("erro ao abrir arquivo de saida\n");
        return 1;
    }

    executar_simulacao("FCFS", escalonador_fcfs);
    executar_simulacao("SJF", escalonador_sjf);
    executar_simulacao("SRTF", escalonador_srtf);
    executar_simulacao("PRIORIDADE PREEMPTIVO", escalonador_prioridade);
    executar_simulacao("ROUND-ROBIN", escalonador_rr);

    printf("\nCompleto com sucesso, dados em %s\n", nome_arquivo_saida);
    fclose(arquivo_saida);

    return 0;
}