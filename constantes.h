#ifndef CONSTANTES_H
#define CONSTANTES_H

#include <sys/types.h>

#define PIPE_CARREGAMENTO "/tmp/pipe_carregamento"
#define PIPE_ALERTAS "/tmp/pipe_alertas"

#define MEM_ESTADO_FILHOS "/tmp/mem_estado"

#define MEM_SIZE sizeof(estrutura_filho)

//definir o intervalo para mandar dados
//definir a relacao de minutos para horas para realizar calculos de potencia

typedef enum{
    ATIVO, MANUTENCAO
}estado;

typedef struct{
    int pid;
    estado estado_atual;
} estrutura_filho;



#endif