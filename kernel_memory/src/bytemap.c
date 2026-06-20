#include "bytemap.h"

void inicializar_bytemap(){
    bytemap= NULL;
    pthread_mutex_init(&mutex_bytemap, NULL);
}

void modificar_bytemap( uint32_t pid, uint32_t tamanio, uint32_t base) {
    pthread_mutex_lock(&mutex_bytemap);
    memset(bytemap + base, (uint8_t)pid, tamanio);
    pthread_mutex_unlock(&mutex_bytemap);
}

void redimensionar_bytemap(uint32_t tamanio_nuevo, uint32_t tamanio_anterior){
    if(bytemap==NULL){
        bytemap=malloc(tamanio_nuevo);
        memset(bytemap, 0, tamanio_nuevo);
        return;
    }
    uint8_t *nuevo = realloc(bytemap, tamanio_nuevo);
    if (nuevo == NULL) {
        fprintf(stderr, "Error: no se pudo redimensionar el bytemap\n");
        return; // ptr_bytemap original sigue valido en el caller, no se perdio memoria
    }
    memset(nuevo + tamanio_anterior, 0, tamanio_nuevo - tamanio_anterior);
    pthread_mutex_lock(&mutex_bytemap);
    bytemap = nuevo; 
    pthread_mutex_unlock(&mutex_bytemap);
    return;
}

