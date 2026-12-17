#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <bits/pthreadtypes.h>
#include <semaphore.h>
#include <unistd.h>
#include "config.h" // Definições de N, P, SALDO_TOTAL, etc.

// Variável global representando o saldo do banco
int banco = SALDO_BANCO;

// Barreira para sincronizar todas as threads antes de começarem a operar
pthread_barrier_t barreira;

// Vetor de contas
conta contas[N];

// Semáforo para proteger acesso ao saldo do banco
sem_t sem_banco;

// Um semáforo por conta para controle individual do saldo
sem_t sem_contas[N];

// Imprime o saldo da conta
void imprimeSaldo(conta *p) {
    printf("Saldo de %d: %d\n", p->id, p->saldo);
}

// Realiza um saque: diminui da conta e aumenta no banco
void sacar(conta *p) {
    unsigned int seed = time(NULL) ^ (p->id * 7919);
    int r = rand_r(&seed) % RANDOM_MAX + 1;

    sem_wait(&sem_contas[p->id - 1]); // Trava a conta para evitar concorrência
    if (p->saldo > r) {
        sem_wait(&sem_banco); // Trava acesso ao banco
        banco += r;
        sem_post(&sem_banco);
        p->saldo -= r;
        printf("Conta de %d sacou %d no banco\n", p->id, r);
    } else {
        printf("Saldo de %d insuficiente\n", p->id);
    }
    sem_post(&sem_contas[p->id - 1]); // Libera a conta
}

// Realiza um depósito: tira do banco e adiciona à conta
void depositar(conta *p) {
    unsigned int seed = time(NULL) ^ (p->id * 7919);
    int r = rand_r(&seed) % RANDOM_MAX + 1;

    sem_wait(&sem_banco); // Trava o banco para verificar saldo
    if (banco > r) {
        banco -= r;
        sem_post(&sem_banco); // Libera banco antes de acessar a conta

        sem_wait(&sem_contas[p->id - 1]);
        p->saldo += r;
        sem_post(&sem_contas[p->id - 1]);

        printf("Conta de %d depositou %d no banco\n", p->id, r);
    } else {
        printf("Saldo do banco insuficiente\n");
        sem_post(&sem_banco); // Libera o banco mesmo se não depositar
    }
}

// Thread que verifica constantemente se o sistema está consistente
void *verifica() {
    pthread_barrier_wait(&barreira); // Aguarda todas as threads estarem prontas

    while (1) {
        int sum = 0;

        // Trava todas as contas para leitura consistente dos saldos
        for (int i = 0; i < N; i++)
            sem_wait(&sem_contas[i]);

        for (int i = 0; i < N; i++)
            sum += contas[i].saldo;

        sem_wait(&sem_banco);
        sum += banco;
        sem_post(&sem_banco);

        // Libera as contas (em ordem inversa para evitar conflitos)
        for (int i = N - 1; i >= 0; i--)
            sem_post(&sem_contas[i]);

        // Valida se o montante está correto
        if (sum != SALDO_TOTAL) {
            printf("Montante incorreto: %d\n", sum);
        } else {
            printf("Montante correto: %d\n", sum);
        }

        sleep(1); // Verifica a cada segundo
    }

    return NULL;
}

// Thread que simula uma conta realizando saques ou depósitos
void *acao(void *arg) {
    conta *p = (conta *)arg;
    unsigned int seed = time(NULL) ^ (p->id * 7919);

    pthread_barrier_wait(&barreira); // Espera sincronização

    for (int i = 0; i < MAX_FOR; i++) {
        int r = rand_r(&seed) % 2;
        if (r == 0) {
            depositar(p);
        } else {
            sacar(p);
        }
        imprimeSaldo(p);
    }

    return NULL;
}

// Thread que realiza transferências entre duas contas aleatórias
void *transacao() {
    unsigned int seed = time(NULL) ^ (7919);
    unsigned int seed2 = time(NULL) ^ (9091);
    int d = rand_r(&seed) % RANDOM_MAX + 1;

    pthread_barrier_wait(&barreira); // Espera todas as threads estarem prontas

    for (int i = 0; i < MAX_FOR; i++) {
        int r = rand_r(&seed) % N;
        int s = rand_r(&seed2) % N;

        if (r == s) continue; // Evita transferir para a mesma conta

        // Ordena os índices para evitar deadlock ao travar
        int min = r < s ? r : s;
        int max = r > s ? r : s;

        sem_wait(&sem_contas[min]);
        sem_wait(&sem_contas[max]);

        if (contas[r].saldo >= d) {
            contas[r].saldo -= d;
            contas[s].saldo += d;
            printf("Transacao entre %d e %d de %d\n", r, s, d);
        }

        sem_post(&sem_contas[max]);
        sem_post(&sem_contas[min]);
    }

    return NULL;
}

// Função principal
int main() {
    struct timeval inicio, fim;
    gettimeofday(&inicio, NULL);

    pthread_t threads[N + 1 + P]; // N contas + P transações + 1 verificação

    pthread_barrier_init(&barreira, NULL, N + P + 1); // Sincronização global

    sem_init(&sem_banco, 0, 1); // Inicializa semáforo do banco
    for (int i = 0; i < N; i++) {
        sem_init(&sem_contas[i], 0, 1); // Um semáforo por conta
    }

    // Cria as threads das contas
    for (int i = 0; i < N; i++) {
        contas[i].saldo = SALDO_INIT;
        contas[i].id = i + 1;
        pthread_create(&threads[i], NULL, acao, &contas[i]);
    }

    // Cria as threads de transações
    for (int i = 0; i < P; i++) {
        pthread_create(&threads[N + i], NULL, transacao, NULL);
    }

    // Cria a thread de verificação
    printf("Criando thread de verificação\n");
    pthread_create(&threads[N + P], NULL, verifica, contas);

    // Aguarda finalização das threads (exceto verificação)
    for (int i = 0; i < N + P; i++) {
        pthread_join(threads[i], NULL);
    }

    // Cancela a thread de verificação 
    pthread_cancel(threads[N + P]);

    pthread_barrier_destroy(&barreira); // Libera barreira

    // Imprime saldo final
    printf("Saldo final do banco: %d\n", banco);
    for (int i = 0; i < N; i++) {
        printf("Saldo final da conta %d: %d\n", contas[i].id, contas[i].saldo);
    }

    // Verificação final de consistência
    printf("Verificando saldo final...\n");
    int sum = 0;
    for (int i = 0; i < N; i++) {
        sum += contas[i].saldo;
    }
    sum += banco;

    if (sum != SALDO_TOTAL) {
        printf("Montante incorreto: %d (esperado %d)\n", sum, SALDO_TOTAL);
    } else {
        printf("Montante correto: %d\n", sum);
    }

    // Libera os semáforos
    sem_destroy(&sem_banco);
    for (int i = 0; i < N; i++) {
        sem_destroy(&sem_contas[i]);
    }

    gettimeofday(&fim, NULL); // Fim

    long segundos = fim.tv_sec - inicio.tv_sec;
    long microssegundos = fim.tv_usec - inicio.tv_usec;
    double tempo_total = segundos + microssegundos * 1e-6;

    printf("Tempo total de execução: %.4f segundos\n", tempo_total);

    return 0;
}
