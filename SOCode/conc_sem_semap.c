#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <bits/pthreadtypes.h>
#include <sys/time.h>
#include <unistd.h>
#include "config.h" // Contém definições como N, P, SALDO_INIT, SALDO_TOTAL, etc.

// Variável global que representa o saldo do banco
int banco = SALDO_BANCO;

// Barreira usada para sincronizar todas as threads antes de começarem a operar
pthread_barrier_t barreira;

// Array com todas as contas
conta contas[N];

// Imprime o saldo de uma conta
void imprimeSaldo(conta *p) {
    printf("Saldo de %d: %d\n", p->id, p->saldo);
}

// Realiza um saque da conta, transferindo para o banco
void sacar(conta *p) {
    unsigned int seed = time(NULL) ^ (p->id * 7919); // Semente única por conta
    int r = rand_r(&seed) % RANDOM_MAX + 1;

    if (p->saldo > r) {
        banco += r;
        p->saldo -= r;
        printf("Conta de %d sacou %d no banco\n", p->id, r);
    } else {
        printf("Saldo de %d insuficiente\n", p->id);
    }
}

// Realiza um depósito da conta para o banco
void depositar(conta *p) {
    unsigned int seed = time(NULL) ^ (p->id * 7919);
    int r = rand_r(&seed) % RANDOM_MAX + 1;

    if (banco > r) {
        banco -= r;
        p->saldo += r;
        printf("Conta de %d depositou %d no banco\n", p->id, r);
    } else {
        printf("Saldo do banco insuficiente\n");
    }
}

// Thread de verificação: garante que a soma total do dinheiro permanece constante
void *verifica() {
    pthread_barrier_wait(&barreira); // Espera todas as threads estarem prontas

    while (1) {
        int sum = 0;
        for (int i = 0; i < N; i++) {
            sum += contas[i].saldo;
        }
        sum += banco;

        if (sum != SALDO_TOTAL) {
            printf("Montante incorreto: %d\n", sum);
        }

        sleep(1); // Verifica a cada segundo
    }

    return NULL;
}

// Thread associada a uma conta, realiza operações de saque ou depósito
void *acao(void *arg) {
    conta *p = (conta *)arg;
    unsigned int seed = time(NULL) ^ (p->id * 7919);

    pthread_barrier_wait(&barreira); // Espera sincronização com outras threads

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

// Thread que realiza transações entre contas aleatórias
void *transacao() {
    unsigned int seed = time(NULL) ^ (7919);
    unsigned int seed2 = time(NULL) ^ (9091);
    int d = rand_r(&seed) % RANDOM_MAX + 1;

    pthread_barrier_wait(&barreira); // Espera sincronização

    for (int i = 0; i < MAX_FOR; i++) {
        int r = rand_r(&seed) % N;
        int s = rand_r(&seed2) % N;
        if (r == s) continue; // Evita transações com a própria conta

        if (contas[r].saldo >= d) {
            contas[r].saldo -= d;
            contas[s].saldo += d;
            printf("Transacao entre %d e %d de %d\n", r, s, d);
        }
    }

    return NULL;
}

int main() {
    struct timeval inicio, fim;
    gettimeofday(&inicio, NULL); // Marca tempo de início

    pthread_t threads[N + 1 + P]; // N contas + P transações + 1 verificação

    pthread_barrier_init(&barreira, NULL, N + P + 1); // Inicializa barreira

    // Cria threads de contas
    for (int i = 0; i < N; i++) {
        contas[i].saldo = SALDO_INIT;
        contas[i].id = i + 1;
        pthread_create(&threads[i], NULL, acao, &contas[i]);
    }

    // Cria threads de transações
    for (int i = 0; i < P; i++) {
        pthread_create(&threads[N + i], NULL, transacao, NULL);
    }

    // Cria thread de verificação
    printf("Criando thread de verificação\n");
    pthread_create(&threads[N + P], NULL, verifica, contas);

    // Espera as threads principais finalizarem
    for (int i = 0; i < N + P; i++) {
        pthread_join(threads[i], NULL);
    }

    // Cancela a thread de verificação 
    pthread_cancel(threads[N + P]);

    pthread_barrier_destroy(&barreira); // Libera a barreira

    // Imprime resultados finais
    printf("Saldo final do banco: %d\n", banco);
    for (int i = 0; i < N; i++) {
        printf("Saldo final da conta %d: %d\n", contas[i].id, contas[i].saldo);
    }

    // Verificação final do montante total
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

    gettimeofday(&fim, NULL); // Fim

    
    long segundos = fim.tv_sec - inicio.tv_sec;
    long microssegundos = fim.tv_usec - inicio.tv_usec;
    double tempo_total = segundos + microssegundos * 1e-6;

    printf("Tempo total de execução: %.4f segundos\n", tempo_total);

    return 0;
}
