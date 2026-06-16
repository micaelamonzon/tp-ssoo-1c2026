#include "memoria.h"

static pthread_mutex_t mutex_memory_stick;

void inicializar_memoria(){
    espacio_reservado = malloc(tamanio_memoria);
    memset(espacio_reservado, 0, tamanio_memoria);
}

bool tamanio_valido(uint32_t direccion_fisica, size_t tamanio){
    return (direccion_fisica + tamanio) > tamanio_memoria;
}

t_paquete* leer_memoria(int socket, uint32_t direccion_fisica, size_t tamanio){
    t_paquete* nuevo_paquete = crear_paquete(LEER_MEM_OK);
    nuevo_paquete->buffer = crear_buffer(sizeof(uint8_t)*tamanio);
    char *datos= string_new();

    pthread_mutex_lock(&mutex_memory_stick);
    memcpy(datos, espacio_reservado, tamanio);
    pthread_mutex_unlock(&mutex_memory_stick);
    
    aniadir_paquete_string(nuevo_paquete, datos);
    free(datos);
    return nuevo_paquete;
}

t_paquete* escribir_memoria(int socket, uint32_t direccion_fisica, char *datos){
    t_paquete* nuevo_paquete = crear_paquete(ESCRIBIR_MEM_OK);
    nuevo_paquete->buffer = crear_buffer(sizeof(uint8_t)*string_length(datos));

    pthread_mutex_lock(&mutex_memory_stick);
    memcpy(espacio_reservado, datos, string_length(datos));
    pthread_mutex_unlock(&mutex_memory_stick);

    aniadir_paquete_string(nuevo_paquete, datos);
    free(datos);
    return nuevo_paquete;
}