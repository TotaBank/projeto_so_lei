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
#include <stdbool.h>
#include <time.h>
#include "constantes.h" //ficheiro onde estao definidos os caminhos e as constantes para ambos os ficheiros
#include <errno.h> //biblioteca utilizada para verificar a existencia do named pipe do sistema

//1 minuto equivale a 12 H
//5 segundos equivalem a 1H simulada, a cada print de energia total fornecida passa 1 hora de simulador
//fator multiplicativo de 12


const int POTENCIA_KW[] = {7,11,22,50,100,150};
const int NUM_POTENCIAS = 6;

bool sou_o_pid_mais_baixo(int indice, int* numero_filhos,estrutura_filho *filhos){
        int pid_mais_baixo = -1;
        for (int i = 0; i < *numero_filhos; i++){ //ciclo for é utilizado para obter o pid mais baixo ativo no momento
            if(pid_mais_baixo == -1 && filhos[i].estado_atual == (estado) ATIVO && filhos[i].pid > 0){ //inicializar com o primeiro estado ativo que encontrar e estiver inicializado
                pid_mais_baixo = filhos[i].pid;
            }

            if((filhos[i].pid < pid_mais_baixo) && filhos[i].estado_atual == (estado) ATIVO){ //caso o filho atual esteja ativo compara com o numero mais baixo
                pid_mais_baixo = filhos[i].pid;
            }
        }

        if(pid_mais_baixo == filhos[indice].pid){
            return true;
        } else {
            return false;
        }
}




int main(int argc, char *argv[]){
    //processamento de argumentos
    if(argc != 2){
        printf("Número de parâmetros inválido, nº atual: %d\n", argc);
        return 1;
    }

    sem_t *semaforo_memoria = sem_open(SEM_MEMORIA, O_CREAT , DEFFILEMODE, 1); // inicializa o semaforo, o ultimo numero é posicao inicial
    if (semaforo_memoria == SEM_FAILED ) {
            printf("Falha na abertura do semaforo\n");
            return -1;
        }
    
    int numero_filhos = atoi(argv[1]);
    int* ptr_numero_filhos = &numero_filhos;
    printf(" %d\n",numero_filhos);
    //Verificar de N é um inteiro Positivo
    if ( numero_filhos <= 0){
        printf("Erro: Valor para N invalido: %d\n", numero_filhos);
        return 1;
    }
    

    //memoria partilhada
    int fd_carregador = shm_open(MEM_ESTADO_FILHOS, O_CREAT | O_RDWR, DEFFILEMODE); //objeto de memoria partilhada (descritor de ficheiro)
    if (fd_carregador == -1 ) {
            // Libertar recursos
            shm_unlink(MEM_ESTADO_FILHOS);
            printf("Falha na abertura da memória partilhada\n");
            return -1;
    }

    int sucessoNaReservaDeEspaco = ftruncate(fd_carregador, numero_filhos*MEM_SIZE); //serve para reservar espaco em memoria do computador, reservar a estrutura * numero de filhos
    if(sucessoNaReservaDeEspaco!=0)
    {
        // Libertar recursos
        close(fd_carregador); // fecha o "ficheiro"
        shm_unlink(MEM_ESTADO_FILHOS);
        printf("Falha no ftruncate\n");
        return 1;
    }

    void* mem_carregador = mmap(0, numero_filhos*MEM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd_carregador, 0); //mapear objeto à memoria do computador
    
    if (mem_carregador == MAP_FAILED) {
        // Libertar recursos
        close(fd_carregador); // fecha o "ficheiro"
        shm_unlink(MEM_ESTADO_FILHOS);
        printf("Falha no mapeamento da memória\n");
        return 1;
    }

    estrutura_filho *filhos = (estrutura_filho*) mem_carregador; //posso agora usar filhos[1], filhos[2], o c calcula automaticamente a posicao correta
                                                                //da estrutura, quando fazemos filhos[0] ele vai escrever no inicio da memoria, quando
                                                                //fazemos filhos[1] ele pega no inicio da memoria e adiciona o tamanho da estrutura
                                                                //estamos a dizer que o ponteiro está localizado na mem_carregador
                                                                //esta porcaria é dificil de entender

    //acho que agora temos que arranjar maneira de fazer com que cada filho acede ao seu pedaco de memoria
    
    //Iniciar a memória partilhada
    sem_wait(semaforo_memoria);
    for (int i=0;i<numero_filhos;i++){
        filhos[i].pid = 0;
        filhos[i].estado_atual = ATIVO;  
        filhos[i].alertar_mudanca_estado = 0;
    }
    sem_post(semaforo_memoria);






    //Criação dos Processos Filhos
    printf("[Pai %d] A criar %d postos de carregamento!\n",getpid(),numero_filhos);
    
    for (int indice=0; indice<numero_filhos; indice++){
        pid_t pid = fork();

        if(pid == -1){
            printf("Erro na criação do fork\n");
            exit(0);
        }else if (pid == 0){ //codigo filho
            //seed aleatória para cada filho                        
            srand(time(NULL)*getpid());


            int valor = rand()%NUM_POTENCIAS;
            int potencia = POTENCIA_KW[valor];                                                                                                                  
            printf("[POSTO %d] Iniciado (índice %d).\n", getpid(), indice);
            sem_wait(semaforo_memoria);
            filhos[indice].pid = getpid(); //coloca o pid certo na memoria
            sem_post(semaforo_memoria);
            //criacao de descritores para named pipes
            int fd_carregamento = open(PIPE_CARREGAMENTO, O_WRONLY); //cria um file descriptor, para escrever apenas
            if (fd_carregamento == -1){
                printf("Erro ao criar um descriptor de ficheiro %s\n", PIPE_CARREGAMENTO);
                perror("erro ao abrir pipe");
                return 1;
            }

            int fd_alertas = open(PIPE_ALERTAS, O_WRONLY); //cria um file descriptor, para escrever apenas
            if (fd_alertas == -1){
                printf("Erro ao criar um descriptor de ficheiro %s\n", PIPE_ALERTAS);
                perror("erro ao abrir pipe");

                close(fd_carregamento);
                return 1;
            }//fim da criacao de descritores para named pipes


            
            int tempo_carregamento = rand()%90+90; // tempo em segundos: dos 90 segundos a 90seg+90seg = 180seg(1.5min -3min)
            time_t tempo_limite = time(NULL) + tempo_carregamento; // usado para a verificacao do timer do while, tempo atual mais os segundos que é suposto executar
            
            //definir a mensagem a ser enviada para o gestor de energia, nunca muda de potencia na sua vida, apenas quando é inicializado
            char mensagem_carregamento[TAMANHO_MENSAGEM_CARREGAMENTO];
            snprintf(mensagem_carregamento, sizeof(mensagem_carregamento), "%d", potencia);

            while(time(NULL) < tempo_limite){
                sleep(INTERVALO_FUNCIONAMENTO_POSTO);
                write(fd_carregamento, mensagem_carregamento, TAMANHO_MENSAGEM_CARREGAMENTO); //anunciar a quantidade de energia fornecida

                sem_wait(semaforo_memoria); 
                //todos os processos devem verificar se alguem entrou em manutencao, caso o processo seja o pid mais baixo manda mensagema ao gestor
                bool sou = sou_o_pid_mais_baixo(indice, ptr_numero_filhos, filhos); //booleano que retorna se é o pid mais baixo

                if(sou){ // se o pid mais baixo for o proprio programa
                    //tem que percorrer outro ciclo for para contar quais os irmaos em manutencao para informar o gestor de energia 
                    //é necessario anunciar o fim das manutencoes, portanto deve ser necessario haver um array com irmaos/filhos em manutencao e 
                    // comparar sempre o estado atual com o estado de manutencao para o filho com o pid mais baixo avisar quem saiu de manutencao
                    char mensagem_alerta[TAMANHO_MENSAGEM_ALERTA]; //declarar uma mensagem limpa

                    for (int i = 0; i < numero_filhos; i++){ //percorrer os irmaos e verificar se é necessario notificar saidas de manutencao ou anunciar manutencoes
                                                            //caso esteja em manutencao e notificar estado esteja a 1 tem que se notificar que entrou em manutencao
                                                            //o mesmo acontece para o estado ativo
                        if(filhos[i].alertar_mudanca_estado == 1){
                            filhos[i].alertar_mudanca_estado = 0;
                            if(filhos[i].estado_atual == (estado) MANUTENCAO){
                                snprintf(mensagem_alerta, TAMANHO_MENSAGEM_ALERTA, "Aviso: O posto %d entrou em manutenção.", filhos[i].pid);
                            } else {
                                snprintf(mensagem_alerta, TAMANHO_MENSAGEM_ALERTA, "Aviso: O posto %d terminou a manutenção.", filhos[i].pid);

                            }
                            write(fd_alertas, mensagem_alerta, TAMANHO_MENSAGEM_ALERTA); //enviar a mensagem para o pipe

                        }

                    }
                }
                sem_post(semaforo_memoria);

                int sortear_manutencao = rand()%20;
                if (sortear_manutencao == 1){ //se sair 1 entra em manutencao
                //quando entra em manutencao o proprio processo atualiza a meoria partilhada e coloca o seu estado em manutencao
                    //alem disso da um sleep de 45 segundos
                    //depois da manutencao é necessario voltar ao estado ativo

                    //entrar em manutencao
                    sem_wait(semaforo_memoria);
                    filhos[indice].estado_atual = (estado) MANUTENCAO;
                    filhos[indice].alertar_mudanca_estado = 1;
                    sem_post(semaforo_memoria);
                    sleep(INTERVALO_MANUTENCAO_POSTO);
                    //sair de manutencao
                    sem_wait(semaforo_memoria);
                    filhos[indice].estado_atual = (estado) ATIVO;
                    filhos[indice].alertar_mudanca_estado = 1;
                    sem_post(semaforo_memoria);
                }

            }

            close(fd_carregamento);//fecha o ficheiro
            close(fd_alertas);//fecha o ficheiro
            exit(0);
        }

       
    }
    for(int i=0; i<numero_filhos; i++){
            wait(NULL);
        }





    close(fd_carregador); //fecha o ficheiro
    shm_unlink(MEM_ESTADO_FILHOS); //remove o segmento de memoria 
    munmap(mem_carregador, numero_filhos*MEM_SIZE); // remove o mmap da memoria
    return 0;
}