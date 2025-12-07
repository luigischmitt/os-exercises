#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>
#include <math.h>
#include <string.h>
#include <sys/time.h>

#define ARRAY_SIZE 10000
#define MIN_VALUE 0
#define MAX_VALUE 100

// Array global de números
int numbers[ARRAY_SIZE];
int sorted_numbers[ARRAY_SIZE];

// Variáveis globais para resultados das threads
double global_mean = 0.0;
double global_median = 0.0;
double global_std_dev = 0.0;

// Estrutura para passar dados para as threads
typedef struct {
    int* data;
    int size;
} thread_data_t;

/**
 * Função para obter tempo atual em microssegundos
 * Utiliza gettimeofday para precisão em microssegundos
 */
long long get_time_microseconds() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long long)tv.tv_sec * 1000000 + tv.tv_usec;
}

/**
 * Gera 10.000 números inteiros aleatórios no intervalo [0,100]
 * Utiliza srand com time(NULL) para semente única
 */
void generate_random_numbers() {
    srand(time(NULL));
    printf("Gerando %d números aleatórios no intervalo [%d, %d]...\n", 
           ARRAY_SIZE, MIN_VALUE, MAX_VALUE);
    
    for (int i = 0; i < ARRAY_SIZE; i++) {
        numbers[i] = rand() % (MAX_VALUE - MIN_VALUE + 1) + MIN_VALUE;
    }
    
    printf("✓ Números gerados com sucesso!\n");
}

/**
 * Função de comparação para qsort (ordenação da mediana)
 */
int compare(const void* a, const void* b) {
    return (*(int*)a - *(int*)b);
}

// === FUNÇÕES PARA CÁLCULOS ESTATÍSTICOS COM THREADS ===

/**
 * Thread para calcular a média aritmética
 * Soma todos os valores e divide pelo total
 */
void* calculate_mean(void* arg) {
    thread_data_t* data = (thread_data_t*)arg;
    long sum = 0;
    
    // Soma todos os valores
    for (int i = 0; i < data->size; i++) {
        sum += data->data[i];
    }
    
    // Calcula média e armazena em variável global
    global_mean = (double)sum / data->size;
    
    printf("Thread MÉDIA: Calculada = %.2f\n", global_mean);
    return NULL;
}

/**
 * Thread para calcular a mediana
 * Ordena os valores e pega o valor central
 */
void* calculate_median(void* arg) {
    thread_data_t* data = (thread_data_t*)arg;
    
    // Copia dados para não modificar o array original
    memcpy(sorted_numbers, data->data, data->size * sizeof(int));
    qsort(sorted_numbers, data->size, sizeof(int), compare);
    
    // Calcula mediana (valor central ou média dos dois centrais)
    if (data->size % 2 == 0) {
        global_median = (sorted_numbers[data->size / 2 - 1] + sorted_numbers[data->size / 2]) / 2.0;
    } else {
        global_median = sorted_numbers[data->size / 2];
    }
    
    printf("Thread MEDIANA: Calculada = %.2f\n", global_median);
    return NULL;
}

/**
 * Thread para calcular o desvio padrão
 * Calcula variância e depois a raiz quadrada
 */
void* calculate_std_deviation(void* arg) {
    thread_data_t* data = (thread_data_t*)arg;
    
    // Calcula média local (necessária para desvio padrão)
    long sum = 0;
    for (int i = 0; i < data->size; i++) {
        sum += data->data[i];
    }
    double mean = (double)sum / data->size;
    
    // Calcula soma dos quadrados das diferenças
    double variance_sum = 0.0;
    for (int i = 0; i < data->size; i++) {
        double diff = data->data[i] - mean;
        variance_sum += diff * diff;
    }
    
    // Calcula variância e desvio padrão
    double variance = variance_sum / data->size;
    global_std_dev = sqrt(variance);
    
    printf("Thread DESVIO PADRÃO: Calculado = %.2f\n", global_std_dev);
    return NULL;
}

// === FUNÇÕES PARA CÁLCULOS ESTATÍSTICOS COM PROCESSOS ===

/**
 * Processo para calcular média
 * Envia resultado via pipe para o processo pai
 */
void process_calculate_mean(int write_fd) {
    long sum = 0;
    
    // Calcula média
    for (int i = 0; i < ARRAY_SIZE; i++) {
        sum += numbers[i];
    }
    double mean = (double)sum / ARRAY_SIZE;
    
    // Envia resultado para processo pai via pipe
    write(write_fd, &mean, sizeof(double));
    close(write_fd);
    _exit(0);  // Usa _exit para evitar flush de buffers e chamadas de atexit
}

/**
 * Processo para calcular mediana
 * Envia resultado via pipe para o processo pai
 */
void process_calculate_median(int write_fd) {
    int sorted_copy[ARRAY_SIZE];
    
    // Copia e ordena dados
    memcpy(sorted_copy, numbers, ARRAY_SIZE * sizeof(int));
    qsort(sorted_copy, ARRAY_SIZE, sizeof(int), compare);
    
    // Calcula mediana
    double median;
    if (ARRAY_SIZE % 2 == 0) {
        median = (sorted_copy[ARRAY_SIZE / 2 - 1] + sorted_copy[ARRAY_SIZE / 2]) / 2.0;
    } else {
        median = sorted_copy[ARRAY_SIZE / 2];
    }
    
    // Envia resultado para processo pai via pipe
    write(write_fd, &median, sizeof(double));
    close(write_fd);
    _exit(0);
}

/**
 * Processo para calcular desvio padrão
 * Envia resultado via pipe para o processo pai
 */
void process_calculate_std_deviation(int write_fd) {
    // Calcula média
    long sum = 0;
    for (int i = 0; i < ARRAY_SIZE; i++) {
        sum += numbers[i];
    }
    double mean = (double)sum / ARRAY_SIZE;
    
    // Calcula variância
    double variance_sum = 0.0;
    for (int i = 0; i < ARRAY_SIZE; i++) {
        double diff = numbers[i] - mean;
        variance_sum += diff * diff;
    }
    
    double variance = variance_sum / ARRAY_SIZE;
    double std_dev = sqrt(variance);
    
    // Envia resultado para processo pai via pipe
    write(write_fd, &std_dev, sizeof(double));
    close(write_fd);
    _exit(0);
}

// === IMPLEMENTAÇÕES DOS 4 CASOS SOLICITADOS ===

/**
 * CASO 1: UMA THREAD (execução sequencial)
 * Todos os cálculos são feitos pela thread principal
 */
void run_single_thread(long long* total_time) {
    printf("\n========================================\n");
    printf("   CASO 1: UMA THREAD (SEQUENCIAL)\n");
    printf("========================================\n");
    
    long long start = get_time_microseconds();
    
    // Cálculo da média
    long sum = 0;
    for (int i = 0; i < ARRAY_SIZE; i++) {
        sum += numbers[i];
    }
    double mean = (double)sum / ARRAY_SIZE;
    printf("Média calculada: %.2f\n", mean);
    
    // Cálculo da mediana
    memcpy(sorted_numbers, numbers, ARRAY_SIZE * sizeof(int));
    qsort(sorted_numbers, ARRAY_SIZE, sizeof(int), compare);
    double median;
    if (ARRAY_SIZE % 2 == 0) {
        median = (sorted_numbers[ARRAY_SIZE / 2 - 1] + sorted_numbers[ARRAY_SIZE / 2]) / 2.0;
    } else {
        median = sorted_numbers[ARRAY_SIZE / 2];
    }
    printf("Mediana calculada: %.2f\n", median);
    
    // Cálculo do desvio padrão
    double variance_sum = 0.0;
    for (int i = 0; i < ARRAY_SIZE; i++) {
        double diff = numbers[i] - mean;
        variance_sum += diff * diff;
    }
    double variance = variance_sum / ARRAY_SIZE;
    double std_dev = sqrt(variance);
    printf("Desvio padrão calculado: %.2f\n", std_dev);
    
    long long end = get_time_microseconds();
    *total_time = end - start;
    
    printf("\nResultados:\n");
    printf("- Média: %.2f\n", mean);
    printf("- Mediana: %.2f\n", median);
    printf("- Desvio Padrão: %.2f\n", std_dev);
    printf("- Tempo total: %lld microssegundos\n", *total_time);
}

/**
 * CASO 2: UM PROCESSO
 * Um processo filho faz todos os cálculos e envia para o pai
 */
void run_single_process(long long* creation_time, long long* total_time) {
    printf("\n========================================\n");
    printf("        CASO 2: UM PROCESSO\n");
    printf("========================================\n");
    
    long long start = get_time_microseconds();
    
    // Cria pipe para comunicação
    int pipe_fd[2];
    if (pipe(pipe_fd) == -1) {
        perror("Erro ao criar pipe");
        exit(1);
    }
    
    long long creation_start = get_time_microseconds();
    
    // Cria processo filho
    pid_t pid = fork();
    if (pid == -1) {
        perror("Erro ao criar processo");
        exit(1);
    }
    
    if (pid == 0) {
        // PROCESSO FILHO: faz todos os cálculos
        close(pipe_fd[0]); // Fecha lado de leitura
        
        // Cálculo da média
        long sum = 0;
        for (int i = 0; i < ARRAY_SIZE; i++) {
            sum += numbers[i];
        }
        double mean = (double)sum / ARRAY_SIZE;
        
        // Cálculo da mediana
        int sorted_copy[ARRAY_SIZE];
        memcpy(sorted_copy, numbers, ARRAY_SIZE * sizeof(int));
        qsort(sorted_copy, ARRAY_SIZE, sizeof(int), compare);
        double median;
        if (ARRAY_SIZE % 2 == 0) {
            median = (sorted_copy[ARRAY_SIZE / 2 - 1] + sorted_copy[ARRAY_SIZE / 2]) / 2.0;
        } else {
            median = sorted_copy[ARRAY_SIZE / 2];
        }
        
        // Cálculo do desvio padrão
        double variance_sum = 0.0;
        for (int i = 0; i < ARRAY_SIZE; i++) {
            double diff = numbers[i] - mean;
            variance_sum += diff * diff;
        }
        double variance = variance_sum / ARRAY_SIZE;
        double std_dev = sqrt(variance);
        
        // Envia todos os resultados via pipe
        write(pipe_fd[1], &mean, sizeof(double));
        write(pipe_fd[1], &median, sizeof(double));
        write(pipe_fd[1], &std_dev, sizeof(double));
        
        close(pipe_fd[1]);
        _exit(0);  // Termina processo filho sem chamar atexit handlers
    }
    
    long long creation_end = get_time_microseconds();
    *creation_time = creation_end - creation_start;
    
    // PROCESSO PAI: recebe resultados
    close(pipe_fd[1]); // Fecha lado de escrita
    
    double mean, median, std_dev;
    read(pipe_fd[0], &mean, sizeof(double));
    read(pipe_fd[0], &median, sizeof(double));
    read(pipe_fd[0], &std_dev, sizeof(double));
    
    close(pipe_fd[0]);
    
    // Aguarda processo filho terminar
    int status;
    waitpid(pid, &status, 0);
    printf("Processo pai: filho terminou com status %d\n", status);
    
    long long end = get_time_microseconds();
    *total_time = end - start;
    
    printf("\nResultados recebidos pelo processo pai:\n");
    printf("- Média: %.2f\n", mean);
    printf("- Mediana: %.2f\n", median);
    printf("- Desvio Padrão: %.2f\n", std_dev);
    printf("- Tempo de criação: %lld microssegundos\n", *creation_time);
    printf("- Tempo total: %lld microssegundos\n", *total_time);
}

/**
 * CASO 3: TRÊS THREADS
 * Uma thread para cada cálculo estatístico
 */
void run_three_threads(long long* creation_time, long long* total_time) {
    printf("\n========================================\n");
    printf("       CASO 3: TRÊS THREADS\n");
    printf("========================================\n");
    
    long long start = get_time_microseconds();
    
    pthread_t threads[3];
    thread_data_t data = {numbers, ARRAY_SIZE};
    
    long long creation_start = get_time_microseconds();
    
    printf("Criando 3 threads...\n");
    
    // Cria três threads, uma para cada cálculo
    if (pthread_create(&threads[0], NULL, calculate_mean, &data) != 0) {
        perror("Erro ao criar thread da média");
        exit(1);
    }
    printf("✓ Thread da média criada\n");
    
    if (pthread_create(&threads[1], NULL, calculate_median, &data) != 0) {
        perror("Erro ao criar thread da mediana");
        exit(1);
    }
    printf("✓ Thread da mediana criada\n");
    
    if (pthread_create(&threads[2], NULL, calculate_std_deviation, &data) != 0) {
        perror("Erro ao criar thread do desvio padrão");
        exit(1);
    }
    printf("✓ Thread do desvio padrão criada\n");
    
    long long creation_end = get_time_microseconds();
    *creation_time = creation_end - creation_start;
    
    printf("Aguardando threads terminarem...\n");
    
    // Aguarda todas as threads terminarem
    for (int i = 0; i < 3; i++) {
        if (pthread_join(threads[i], NULL) != 0) {
            perror("Erro ao aguardar thread");
            exit(1);
        }
    }
    printf("✓ Todas as threads terminaram\n");
    
    long long end = get_time_microseconds();
    *total_time = end - start;
    
    printf("\nResultados das threads (armazenados em variáveis globais):\n");
    printf("- Média: %.2f\n", global_mean);
    printf("- Mediana: %.2f\n", global_median);
    printf("- Desvio Padrão: %.2f\n", global_std_dev);
    printf("- Tempo de criação das threads: %lld microssegundos\n", *creation_time);
    printf("- Tempo total: %lld microssegundos\n", *total_time);
}

/**
 * CASO 4: TRÊS PROCESSOS
 * Um processo para cada cálculo estatístico
 */
void run_three_processes(long long* creation_time, long long* total_time) {
    printf("\n========================================\n");
    printf("      CASO 4: TRÊS PROCESSOS\n");
    printf("========================================\n");
    
    long long start = get_time_microseconds();
    
    // Cria pipes para cada processo
    int pipe_mean[2], pipe_median[2], pipe_std[2];
    
    if (pipe(pipe_mean) == -1 || pipe(pipe_median) == -1 || pipe(pipe_std) == -1) {
        perror("Erro ao criar pipes");
        exit(1);
    }
    printf("✓ Pipes criados\n");
    
    long long creation_start = get_time_microseconds();
    
    printf("Criando 3 processos...\n");
    
    // Cria processo para média
    pid_t pid_mean = fork();
    if (pid_mean == -1) {
        perror("Erro ao criar processo da média");
        exit(1);
    }
    if (pid_mean == 0) {
        close(pipe_mean[0]); // Fecha lado de leitura
        process_calculate_mean(pipe_mean[1]);
    }
    printf("✓ Processo da média criado (PID: %d)\n", pid_mean);
    
    // Cria processo para mediana
    pid_t pid_median = fork();
    if (pid_median == -1) {
        perror("Erro ao criar processo da mediana");
        exit(1);
    }
    if (pid_median == 0) {
        close(pipe_median[0]); // Fecha lado de leitura
        process_calculate_median(pipe_median[1]);
    }
    printf("✓ Processo da mediana criado (PID: %d)\n", pid_median);
    
    // Cria processo para desvio padrão
    pid_t pid_std = fork();
    if (pid_std == -1) {
        perror("Erro ao criar processo do desvio padrão");
        exit(1);
    }
    if (pid_std == 0) {
        close(pipe_std[0]); // Fecha lado de leitura
        process_calculate_std_deviation(pipe_std[1]);
    }
    printf("✓ Processo do desvio padrão criado (PID: %d)\n", pid_std);
    
    long long creation_end = get_time_microseconds();
    *creation_time = creation_end - creation_start;
    
    // Processo pai: fecha lados de escrita e lê resultados
    close(pipe_mean[1]);
    close(pipe_median[1]);
    close(pipe_std[1]);
    
    printf("Processo pai coletando resultados...\n");
    
    double mean, median, std_dev;
    read(pipe_mean[0], &mean, sizeof(double));
    read(pipe_median[0], &median, sizeof(double));
    read(pipe_std[0], &std_dev, sizeof(double));
    
    close(pipe_mean[0]);
    close(pipe_median[0]);
    close(pipe_std[0]);
    
    printf("Aguardando processos filhos terminarem...\n");
    
    // Aguarda todos os processos filhos terminarem
    int status;
    waitpid(pid_mean, &status, 0);
    printf("✓ Processo da média terminou\n");
    waitpid(pid_median, &status, 0);
    printf("✓ Processo da mediana terminou\n");
    waitpid(pid_std, &status, 0);
    printf("✓ Processo do desvio padrão terminou\n");
    
    long long end = get_time_microseconds();
    *total_time = end - start;
    
    printf("\nResultados coletados pelo processo pai:\n");
    printf("- Média: %.2f\n", mean);
    printf("- Mediana: %.2f\n", median);
    printf("- Desvio Padrão: %.2f\n", std_dev);
    printf("- Tempo de criação dos processos: %lld microssegundos\n", *creation_time);
    printf("- Tempo total: %lld microssegundos\n", *total_time);
}

/**
 * FUNÇÃO PRINCIPAL
 * Executa os 4 casos e gera tabela comparativa
 */
int main() {
    printf("================================================\n");
    printf("     EXERCÍCIO: THREADS vs PROCESSOS\n");
    printf("   Análise Completa de Performance\n");
    printf("================================================\n");
    printf("Dataset: %d números inteiros no intervalo [%d, %d]\n", 
           ARRAY_SIZE, MIN_VALUE, MAX_VALUE);
    
    // Gera os dados uma única vez
    generate_random_numbers();
    
    // Variáveis para armazenar tempos de execução
    long long time1 = 0;                    // 1 thread (sequencial)
    long long creation_time2 = 0, time2 = 0; // 1 processo
    long long creation_time3 = 0, time3 = 0; // 3 threads
    long long creation_time4 = 0, time4 = 0; // 3 processos
    
    // Executa os 4 casos conforme solicitado
    run_single_thread(&time1);
    run_single_process(&creation_time2, &time2);
    run_three_threads(&creation_time3, &time3);
    run_three_processes(&creation_time4, &time4);
    
    // === TABELA DE COMPARAÇÃO SOLICITADA ===
    printf("\n\n================================================\n");
    printf("           TABELA DE COMPARAÇÃO\n");
    printf("     (Tempos de Execução e Criação)\n");
    printf("================================================\n");
    printf("┌─────────────────────┬──────────────┬──────────────┬──────────┐\n");
    printf("│ Implementação       │ Criação (μs) │ Total (μs)   │ Speedup  │\n");
    printf("├─────────────────────┼──────────────┼──────────────┼──────────┤\n");
    printf("│ 1 Thread            │      N/A     │ %9lld    │  1.00x   │\n", time1);
    printf("│ 1 Processo          │ %9lld    │ %9lld    │  %.2fx   │\n", 
           creation_time2, time2, (double)time1/time2);
    printf("│ 3 Threads           │ %9lld    │ %9lld    │  %.2fx   │\n", 
           creation_time3, time3, (double)time1/time3);
    printf("│ 3 Processos         │ %9lld    │ %9lld    │  %.2fx   │\n", 
           creation_time4, time4, (double)time1/time4);
    printf("└─────────────────────┴──────────────┴──────────────┴──────────┘\n");
    
    // Análise dos resultados
    printf("\n================================================\n");
    printf("            ANÁLISE DOS RESULTADOS\n");
    printf("================================================\n");
    
    printf("1. OVERHEAD DE CRIAÇÃO:\n");
    printf("   - Processos: %.1f%% do tempo total\n", 
           (double)creation_time4/time4 * 100);
    printf("   - Threads: %.1f%% do tempo total\n", 
           (double)creation_time3/time3 * 100);
    
    printf("\n2. COMPARAÇÃO DE PERFORMANCE:\n");
    if (time3 < time1) {
        printf("   ✓ Threads trouxeram benefício: %.1f%% mais rápido\n", 
               ((double)time1/time3 - 1.0) * 100);
    } else {
        printf("   ✗ Threads tiveram overhead: %.1f%% mais lento\n", 
               ((double)time3/time1 - 1.0) * 100);
    }
    
    if (time4 < time1) {
        printf("   ✓ Processos trouxeram benefício: %.1f%% mais rápido\n", 
               ((double)time1/time4 - 1.0) * 100);
    } else {
        printf("   ✗ Processos tiveram overhead: %.1f%% mais lento\n", 
               ((double)time4/time1 - 1.0) * 100);
    }
    
    printf("\n3. THREADS vs PROCESSOS:\n");
    if (time3 < time4) {
        printf("   → Threads são %.1f%% mais rápidas que processos\n", 
               ((double)time4/time3 - 1.0) * 100);
    } else {
        printf("   → Processos são %.1f%% mais rápidos que threads\n", 
               ((double)time3/time4 - 1.0) * 100);
    }
    
    printf("\n4. CONCLUSÃO:\n");
    printf("   Para este problema específico:\n");
    if (time1 < time3 && time1 < time4) {
        printf("   → A versão sequencial foi mais eficiente\n");
        printf("   → O overhead de paralelização não se justificou\n");
    } else {
        printf("   → A paralelização trouxe benefícios de performance\n");
    }
    
    printf("\n================================================\n");
    printf("              EXPERIMENTO CONCLUÍDO\n");
    printf("================================================\n");
    
    return 0;
}
