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

#include "constantes.h" //ficheiro onde estao definidos os caminhos e as constantes para ambos os ficheiros

//estava agora a pensar sobre o uso dos sinais, sera que eu tenho que fazer com que o processo espere para mandar a mensagem da quantidade que esta a carregar para nao mandarem
//mensagem ao mesmo tempo?? nao vejo grande sentido, falar com o salvador

const int POTENCIA_KW[] = {7,11,22,50,100,150};
const int NUM_POTENCIAS = 6;

bool sou_o_pid_mais_baixo(int indice, int* numero_flhos,estrutura_filho *filhos){
        int pid_mais_baixo = -1;
        for (int i = 0; i < numero_flhos; i++){ //ciclo for é utilizado para obter o pid mais baixo ativo no momento
            if(pid_mais_baixo == -1 && filhos[i].estado_atual == (estado) ATIVO){ //inicializar com o primeiro estado ativo que encontrar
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
void executar_posto(int indice, estrutura_filho *filhos, int* numero_flhos){ // o indice é passado para identificar o posto na memoria partilhada, o ponteiro para a estrutura é usado para aceder aos dados, o numero de filhos é utilizado para conseguir procurar todos os irmaos em manutencao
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


    
    int tempo_carregamento = rand()%90+30; // tempo em segundos: dos 30 segundos a 30seg+90seg = 120 seg(30seg-2min)
    time_t tempo_limite = time(NULL) + tempo_carregamento; // usado para a verificacao do timer do while, tempo atual mais os segundos que é suposto executar
    
    //definir a mensagem a ser enviada para o gestor de energia, nunca muda de potencia na sua vida, apenas quando é inicializado
    char mensagem_carregamento[TAMANHO_MENSAGEM_CARREGAMENTO];
    snprintf(mensagem_carregamento, sizeof(mensagem_carregamento), "%d", potencia);

    while(time(NULL) < tempo_limite){
        sleep(INTERVALO_FUNCIONAMENTO_POSTO);
        write(fd_carregamento, mensagem_carregamento, sizeof(mensagem_carregamento));



        //todos os processos devem verificar se alguem entrou em manutencao, caso o processo seja o pid mais baixo manda mensagema ao gestor
        bool sou = sou_o_pid_mais_baixo(indice, numero_flhos, filhos); //booleano que retorna se é o pid mais baixo

        if(sou){ // se o pid mais baixo for o proprio programa
            //tem que percorrer outro ciclo for para contar quais os irmaos em manutencao para informar o gestor de energia 
            //é necessario anunciar o fim das manutencoes, portanto deve ser necessario haver um array com irmaos/filhos em manutencao e 
            // comparar sempre o estado atual com o estado de manutencao para o filho com o pid mais baixo avisar quem saiu de manutencao
            char mensagem_alerta[TAMANHO_MENSAGEM_CARREGAMENTO]; //declarar uma mensagem limpa

            for (int i = 0; i < numero_flhos; i++){ //percorrer os irmaos e verificar se é necessario notificar saidas de manutencao ou anunciar manutencoes
                                                    //caso esteja em manutencao e notificar estado esteja a 1 tem que se notificar que entrou em manutencao
                                                    //o mesmo acontece para o estado ativo
                if(filhos[i].alertar_mudanca_estado == 1){
                    filhos[i].alertar_mudanca_estado == 0;
                    if(filhos[i].estado_atual == (estado) MANUTENCAO){
                        snprintf(fd_alertas, TAMANHO_MENSAGEM_ALERTA, "Aviso: O posto %d entrou em manutenção.", filhos[i].pid);
                    } else {
                        snprintf(fd_alertas, TAMANHO_MENSAGEM_ALERTA, "Aviso: O posto %d terminou a manutenção.", filhos[i].pid);

                    }
                }

                write(fd_alertas, mensagem_alerta, strlen(mensagem_alerta)+1); //enviar a mensagem para o pipe
            }
        }

        //anunciar a quantidade de energia a fornecer --por fazer
        

        int sortear_manutencao = rand()%10;
        if (sortear_manutencao%4 == 0){ //se sair 4 ou 8 entra em manutencao
           //quando entra em manutencao o proprio processo atualiza a meoria partilhada e coloca o seu estado em manutencao
            //alem disso da um sleep de 45 segundos
            //depois da manutencao é necessario voltar ao estado ativo

            //entrar em manutencao
            filhos[indice].estado_atual = (estado) MANUTENCAO;
            filhos[indice].alertar_mudanca_estado = 1;

            sleep(INTERVALO_MANUTENCAO_POSTO);
            //sair de manutencao
            filhos[indice].estado_atual = (estado) ATIVO;
            filhos[indice].alertar_mudanca_estado = 1;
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
    int* ptr_numero_filhos = &numero_filhos;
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
        filhos[i].alertar_mudanca_estado= 0;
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
            executar_posto(i, filhos, ptr_numero_filhos);
        }else{
            wait(NULL);

        }

    }




    close(fd_carregador); //fecha o ficheiro
    shm_unlink(MEM_ESTADO_FILHOS); //remove o segmento de memoria 
    munmap(mem_carregador, MEM_SIZE); // remove o mmap da memoria
    return 0;
}