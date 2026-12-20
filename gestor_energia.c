#include <stdio.h>
#include <semaphore.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>  
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h> //biblioteca utilizada para verificar a existencia do named pipe do sistema
#include <stdlib.h>

#include "constantes.h" //ficheiro onde estao definidos os caminhos e as constantes para ambos os ficheiros

//1 minuto equivale a 12 H
//5 segundos equivalem a 1H simulada, a cada print de energia total fornecida passa 1 hora de simulador
//fator multiplicativo de 12


void tratar_sinal(int sig) {
    printf("CTRL+C detetado");
    // unlink nos fifos (neste caso da memoria partilhada)
    shm_unlink(MEM_ESTADO_FILHOS); //remove o segmento de memoria 
    unlink(PIPE_CARREGAMENTO);
    unlink(PIPE_ALERTAS);
    sem_unlink(SEM_MEMORIA);

    exit(1);
}
int main(void){
    signal(SIGINT, tratar_sinal); //tratar ctrl-c

    //criacao named pipes (ficheiros)
    if((mkfifo(PIPE_CARREGAMENTO, 0666)) == -1 && errno != EEXIST){
        printf("Erro ao criar o named pipe %s", PIPE_CARREGAMENTO);
        return 1;
    }
    if((mkfifo(PIPE_ALERTAS, 0666)) == -1 && errno != EEXIST){
        printf("Erro ao criar o named pipe %s", PIPE_ALERTAS);
        return 1;
    }
    // fim da criacao named pipes


    //criacao de descritores para named pipes
    int fd_carregamento = open(PIPE_CARREGAMENTO, O_RDWR); //cria um file descriptor, para escrever apenas, adicionamos escrita e leitura mesmo so havendo leitura para que se fecharem 
                                                            // os pipes o select das mensagens do pipe continue pronto 
    if (fd_carregamento == -1){
        printf("Erro ao criar um descriptor de ficheiro %s", PIPE_CARREGAMENTO);
        return 1;
    }

    int fd_alertas = open(PIPE_ALERTAS, O_RDWR); //cria um file descriptor, para escrever apenas
    if (fd_alertas == -1){
        printf("Erro ao criar um descriptor de ficheiro %s", PIPE_ALERTAS);
        return 1;
    }//fim da criacao de descritores para named pipes

    //criacao da lista de file descriptors para a utilizacao do select
    fd_set lista_fd;
    
    // de acordo com o pdf do professor
    //o select toma como parametro inicial o fd maior + 1 e a lista de descritores para ler
    //tambem poderia tomar uma lista para escrita, condicoes excecionais e um campo de tempo para timeout
    //mas nao vamos utilizar os restantes, apenas os dois iniciais
    int max_fd = fd_carregamento;
    if(fd_alertas > max_fd) max_fd=fd_alertas;


    //dados para calcular potencias e energia carregadada
    int contagem_carregadores = 0;
    int potencia_atual =0;
    double energia_total_fornecida = 0.0;
    while(1){

    FD_ZERO(&lista_fd); //inicializa o conjunto de descritores vazio
    FD_SET(fd_carregamento, &lista_fd);
    FD_SET(fd_alertas, &lista_fd);

    //estrutura para poder utilizar o timeout do select para saber quantos postos existem e quanta energia estao a fornecer
    struct timeval  timeout_value;
    timeout_value.tv_sec = 3;
    timeout_value.tv_usec = 0;

    
    int leitor_fd = select(max_fd+1, &lista_fd, NULL, NULL, &timeout_value); // este comando vai fazer com que o programa espere por uma mensagem
    
    if (leitor_fd == -1){
        printf("Erro na criacao da lista para leitura de descritores");
        return 1;
    } else if (leitor_fd == 0){
        
        //quando nao recebe valores ao fim de 3 segundos acontece isto
        //com um fator de 12 (h_simuladas / min execucao), 100kw * 1 min execucao * 12 = 1200 kwh
        //                                                 100kw * 5 seg "(1/12)"" * 12 = 100kw
        // 5 segundos = 1/12 min
        energia_total_fornecida += (potencia_atual*(1.0/12.0)*FATOR_MULTIPLICATIVO);
        printf("[DADOS] Energia total fornecida: %.2f kWh| [DADOS] Potência a ser fornecida: %d kW | [DADOS] Carregadores ativos: %d\n", energia_total_fornecida, potencia_atual, contagem_carregadores);
        contagem_carregadores = 0;
        potencia_atual = 0;
        
    }
    if (FD_ISSET(fd_carregamento, &lista_fd)){ //bloco de codigo para tratar mensagens de carregamento
        char mensagem_carregamento[TAMANHO_MENSAGEM_CARREGAMENTO];
        ssize_t n = read(fd_carregamento, mensagem_carregamento, TAMANHO_MENSAGEM_CARREGAMENTO);
        if (n>0){
            contagem_carregadores = contagem_carregadores + 1; //conta o valor como carregador ativo
            potencia_atual = potencia_atual + atoi(mensagem_carregamento);
        }
        
    }
    if (FD_ISSET(fd_alertas, &lista_fd)){ //bloco de codigo para tratar mensagens de alerta
        char mensagem_alerta[TAMANHO_MENSAGEM_ALERTA];
        ssize_t n = read(fd_alertas, mensagem_alerta, TAMANHO_MENSAGEM_ALERTA);
        if (n>0){
            printf("%s\n", mensagem_alerta);
        }
        
    }

    }

    /* teste leitura de uma mensagem
    char mensagem[60];
    read(fd_carregamento, mensagem, sizeof(mensagem));
    printf("%s",mensagem);
    */

    
    
    //Limpeza Final
    close(fd_carregamento);
    close(fd_alertas);
    unlink(PIPE_CARREGAMENTO);
    unlink(PIPE_ALERTAS);
    shm_unlink(MEM_ESTADO_FILHOS); 
    sem_unlink(SEM_MEMORIA);

    return 0;
    


}