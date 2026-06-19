#ifndef MANEJO_STICKS_H_
#define MANEJO_STICKS_H_

#include <stdint.h>
#include <pthread.h>
#include <commons/collections/list.h>

typedef struct {
    pthread_t hilo_memory_stick;
    int socket;
    uint32_t tamano;
    uint32_t dir_inicio;  //Dirección física donde inicia el MS en el espacio total de memoria
    char* ip;
    char* puerto;
    pthread_mutex_t mutex_acceso_memory_stick;
} t_data_memory_stick;

void agregar_memory_stick(t_data_memory_stick*, t_list*);
t_data_memory_stick* obtener_memory_stick(uint32_t, t_list*);

#endif