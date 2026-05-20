#ifndef ATENDER_CLIENTES_H
#define ATENDER_CLIENTES_H

#include <utils/server.h> 
#include <utils/mensajes.h>
#include <pthread.h>
#include <commons/collections/list.h>
#include <stdbool.h>
#include "globales.h"

typedef struct{
    pthread_t hilo_cpu;
    int socket;
    int id;
}t_data_cpu;

typedef struct {
    pthread_t hilo_memory_stick;
    int socket;
    uint32_t tamano;
    char* ip;
    char* puerto;
} t_data_memory_stick;

void* atender_cpu(void * arg);
void* atender_memory_stick(void* arg);
void* identificar_clientes(void*);
void* atender_swap(void*);
void* atender_scheduler(void*);

#endif