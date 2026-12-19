#include <stdio.h>
#include <semaphore.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>  
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "caminhos_pipe.c" //ficheiro onde estao definidos os caminhos para os pipes
int main(){
    
    
    int fd_carregamento = open(PIPE_CARREGAMENTO, O_WRONLY); //cria um file descriptor, para escrever apenas
    if (fd_carregamento == -1){
        printf("Erro ao criar um descriptor de ficheiro do \'PIPE_CARREGAMENTO\'\n");
        return 1;
    }

    char mensagem[60];
    snprintf(mensagem, sizeof(mensagem), "Primeira Mensagem!");
    write(fd_carregamento, mensagem, strlen(mensagem)+1);
    close(fd_carregamento);

    return 0;
}