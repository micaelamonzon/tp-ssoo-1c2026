#include "memoria.h"

static pthread_mutex_t mutex_memory_stick;

void inicializar_memoria(){
    espacio_reservado = malloc(tamanio_memoria);
    memset(espacio_reservado, 0, tamanio_memoria);
    pthread_mutex_init(&mutex_memory_stick, NULL);
}

bool tamanio_valido(uint32_t direccion_fisica, uint32_t tamanio){
    return (direccion_fisica + tamanio) <= (uint32_t)tamanio_memoria;
}

t_paquete* leer_memoria(uint32_t direccion_fisica, uint32_t tamanio){
    t_paquete* nuevo_paquete = crear_paquete(LEER_MEM_OK);
    nuevo_paquete->buffer = crear_buffer(tamanio);

    if(tamanio == 0){
        return nuevo_paquete;
    }

    usleep(memory_delay * 1000);

    pthread_mutex_lock(&mutex_memory_stick);
    //Copia directa al stream del buffer, sin malloc intermedio
    memcpy(nuevo_paquete->buffer->stream, espacio_reservado + direccion_fisica, tamanio);
    pthread_mutex_unlock(&mutex_memory_stick);

    return nuevo_paquete;
}

t_paquete* escribir_memoria(uint32_t direccion_fisica, void* datos, uint32_t tamanio){
    t_paquete* nuevo_paquete = crear_paquete(ESCRIBIR_MEM_OK);
    nuevo_paquete->buffer = crear_buffer(0);

    if(tamanio == 0){
        return nuevo_paquete;
    }

    usleep(memory_delay * 1000);

    pthread_mutex_lock(&mutex_memory_stick);
    memcpy(espacio_reservado + direccion_fisica, datos, tamanio);
    pthread_mutex_unlock(&mutex_memory_stick);

    return nuevo_paquete;
}