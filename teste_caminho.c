#include <stdio.h>

int main(int argc, char *argv[]){
    printf("Valor de argc: %d\n", argc); //assim le quantos argumentos estao a ser passados
                                // caso utilize teste_caminho.exe 23 45, como estao a ser passados 2 argumentos vai retornar 3 
    printf("valor do primeiro argumento: %s\n", argv[0]);

    //tenho que utilizar atoi para converter string em inteiro
}