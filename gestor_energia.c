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
    int fd_carregamento = open(PIPE_CARREGAMENTO, O_RDONLY); //cria um file descriptor, para escrever apenas
    if (fd_carregamento == -1){
        printf("Erro ao criar um descriptor de ficheiro %s", PIPE_CARREGAMENTO);
        return 1;
    }

    int fd_alertas = open(PIPE_ALERTAS, O_RDONLY); //cria um file descriptor, para escrever apenas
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
    while(1){

    FD_ZERO(&lista_fd); //inicializa o conjunto de descritores vazio
    FD_SET(fd_carregamento, &lista_fd);
    FD_SET(fd_alertas, &lista_fd);

    int leitor_fd = select(max_fd+1, &lista_fd, NULL, NULL, NULL); // este comando vai fazer com que o programa espere por uma mensagem

    if (leitor_fd == -1){
        printf("Erro na criacao da lista para leitura de descritores");
        return 1;
    }
    if (FD_ISSET(fd_carregamento, &lista_fd)){ //bloco de codigo para tratar mensagens de carregamento
        char mensagem_carregamento[TAMANHO_MENSAGEM_CARREGAMENTO];
        ssize_t n = read(fd_carregamento, mensagem_carregamento, TAMANHO_MENSAGEM_CARREGAMENTO);
        if (n>0){                                                           
            printf("%s\n", mensagem_carregamento);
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