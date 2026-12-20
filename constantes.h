#ifndef CONSTANTES_H
#define CONSTANTES_H

#define PIPE_CARREGAMENTO "/tmp/pipe_carregamento"
#define PIPE_ALERTAS "/tmp/pipe_alertas"

#define MEM_ESTADO_FILHOS "/mem_estado"

#define SEM_MEMORIA "/sem_memoria"

// falta definir a relacao de minutos para horas para realizar calculos de potencia
#define INTERVALO_FUNCIONAMENTO_POSTO 5 //intervalo de segundos para enviar a energia e decidir se entra em manutencao
#define INTERVALO_MANUTENCAO_POSTO 45 //tempo de manutencao do posto

#define TAMANHO_MENSAGEM_CARREGAMENTO 20
#define TAMANHO_MENSAGEM_ALERTA 100
typedef enum{
    ATIVO, MANUTENCAO
}estado;

typedef struct{
    int pid;
    estado estado_atual;
    int alertar_mudanca_estado; //caso esteja a 0 nao é necessario anunciar a mudanca de estado, se estiver a 1 anunciar o estado anterior
} estrutura_filho;

#define MEM_SIZE sizeof(estrutura_filho)

#endif