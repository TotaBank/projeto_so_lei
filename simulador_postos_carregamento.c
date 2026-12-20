#include <stdio.h>
#include <stdlib.h>
#include <semaphore.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>  
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>

#include "constantes.h" //ficheiro onde estao definidos os caminhos e as constantes para ambos os ficheiros

const int POTENCIA_KW[] = {7,11,22,50,100,150};
const int NUM_POTENCIAS = 6;

void executar_posto(int indice){
    //seed aleatória para cada filho
    srand(time(NULL)*getpid());

    int valor = rand()%NUM_POTENCIAS;
    int potencia = POTENCIA_KW[valor];                                                                                                                  
    printf("[POSTO %d] Iniciado (índice %d).\n", getpid(), indice);
    
    //criacao de descritores para named pipes
    int fd_carregamento = open(PIPE_CARREGAMENTO, O_WRONLY); //cria um file descriptor, para escrever apenas
    if (fd_carregamento == -1){
        printf("Erro ao criar um descriptor de ficheiro %s", PIPE_CARREGAMENTO);
        return 1;
    }

    int fd_alertas = open(PIPE_ALERTAS, O_WRONLY); //cria um file descriptor, para escrever apenas
    if (fd_alertas == -1){
        printf("Erro ao criar um descriptor de ficheiro %s", PIPE_ALERTAS);
        close(fd_carregamento);
        return 1;
    }//fim da criacao de descritores para named pipes

    //tem que se criar um tempo limite para o carregamento como 24H
    //tem que se criar um tempo regular para enviar o estado do carregamento, e um desses pode fazer com que o carregador entre em manutencao

    //criar um minimo tempo de carregamento e um maximo
    int tempo_carregamento = rand()%90+30; // dos 30 segundos a 30seg+90seg = 120 seg(30seg-2min)
    //como é que vou aplicar o tempo de carregamento?
    //talvez registe o momento em que comeca a carregar e a cada 5 segundos quando enviar a mensagem verifica sempre se ultrapassou o tempo de carregamento

    //todos os processos devem verificar se alguem entrou em manutencao, caso o processo seja o pid mais baixo manda mensagema ao gestor
    while(1){
        sleep(5);
        int valor = rand()%10;
        if (valor%4 == 0){ //4, 8 entra em manutencao
            entrar_em_manutencao(); //quando entra em manutencao o proprio processo atualiza a meoria partilhada e coloca o seu estado em manutencao
                                    //alem disso da um sleep de 45 segundos
                                    //depois da manutencao é necessario voltar ao estado ativo
            estado_ativo(); //falta fazer a funcao para entrar no estado ativo
        }
    }

    close(fd_carregamento);//fecha o ficheiro
    close(fd_alertas);//fecha o ficheiro
    
}



int main(int argc, char *argv[]){
    //processamento de argumentos
    if(argc != 2){
        printf("Número de parâmetros inválido, nº atual: %d", argc);
        return 1;
    }
    
    int numero_filhos = atoi(argv[1]);
    printf(" %d\n",numero_filhos);
    //Verificar de N é um inteiro Positivo
    if ( numero_filhos <= 0){
        printf("Erro: Valor para N invalido: %d\n", numero_filhos);
        return 1;
    }
    

    //memoria partilhada
    int fd_carregador = shm_open(MEM_ESTADO_FILHOS, O_CREAT | O_RDWR | O_EXCL, DEFFILEMODE); //objeto de memoria partilhada (descritor de ficheiro)
    if (fd_carregador == -1) {
            // Libertar recursos
            shm_unlink(MEM_ESTADO_FILHOS);
            printf("Falha na abertura da memória partilhada");
            return -1;
    }

    int sucessoNaReservaDeEspaco = ftruncate(fd_carregador, numero_filhos*MEM_SIZE); //serve para reservar espaco em memoria do computador, reservar a estrutura * numero de filhos
    if(sucessoNaReservaDeEspaco!=0)
    {
        // Libertar recursos
        close(fd_carregador); // fecha o "ficheiro"
        shm_unlink(MEM_ESTADO_FILHOS);
        printf("Falha no ftruncate");
        return 1;
    }

    void* mem_carregador = mmap(0, numero_filhos*MEM_SIZE, PROT_WRITE, MAP_SHARED, fd_carregador, 0); //mapear objeto à memoria do computador
    
    if (mem_carregador == MAP_FAILED) {
        // Libertar recursos
        close(fd_carregador); // fecha o "ficheiro"
        shm_unlink(MEM_ESTADO_FILHOS);
        printf("Falha no mapeamento da memória");
        return 1;
    }

    estrutura_filho *filhos = (estrutura_filho*) mem_carregador; //posso agora usar filhos[1], filhos[2], o c calcula automaticamente a posicao correta
                                                                //da estrutura, quando fazemos filhos[0] ele vai escrever no inicio da memoria, quando
                                                                //fazemos filhos[1] ele pega no inicio da memoria e adiciona o tamanho da estrutura
                                                                //estamos a dizer que o ponteiro está localizado na mem_carregador
                                                                //esta porcaria é dificil de entender

    //acho que agora temos que arranjar maneira de fazer com que cada filho acede ao seu pedaco de memoria
    
    //Iniciar a memória partilhada
    for (int i=0;i<numero_filhos;i++){
        filhos[i].pid =0;
        filhos[i].estado_atual = ATIVO;  
    }






    //Criação dos Processos Filhos
    printf("[Pai %d] A criar %d postos de carregamento!\n",getpid(),numero_filhos);
    
    for (int i=0; i<numero_filhos; i++){
        pid_t pid = fork();

        if(pid == -1){
            printf("Erro na criação do fork");
            exit(0);
        }else if (pid == 0){
            // Filho
            //executar_posto(i, n, filho, sem); //falta criar o semáforo
        }else{
            wait(NULL);

        }

    }




    close(fd_carregador); //fecha o ficheiro
    shm_unlink(MEM_ESTADO_FILHOS); //remove o segmento de memoria 
    munmap(mem_carregador, MEM_SIZE); // remove o mmap da memoria
    return 0;
}