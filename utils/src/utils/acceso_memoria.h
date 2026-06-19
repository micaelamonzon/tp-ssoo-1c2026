#ifndef ACCESO_MEMORIA_H_
#define ACCESO_MEMORIA_H_

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <commons/collections/list.h>
#include "mensajes.h"

extern t_log* logger;

typedef struct {
    pthread_t hilo_memory_stick;
    int socket;
    uint32_t tamano;
    uint32_t dir_inicio;  //Dirección física donde inicia el MS en el espacio total de memoria
    char* ip;
    char* puerto;
    pthread_mutex_t mutex_acceso_memory_stick;
} t_data_memory_stick;

typedef enum {
    MEM_LEER,
    MEM_ESCRIBIR
} t_op_memoria;

//Administración de la lista de Memory Sticks
void agregar_memory_stick(t_data_memory_stick*, t_list*);
t_data_memory_stick* obtener_memory_stick(uint32_t, t_list*);

//Acceso a la memoria distribuida en los Memory Sticks
void* leer_de_memoria(uint32_t dir_fisica, uint32_t tamanio, t_list* lista, pthread_mutex_t* mutex_lista);
bool escribir_en_memoria(uint32_t dir_fisica, void* datos, uint32_t tamanio, t_list* lista, pthread_mutex_t* mutex_lista);

#endif