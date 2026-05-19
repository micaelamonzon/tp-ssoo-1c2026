#ifndef ATENDER_CLIENTES_H
#define ATENDER_CLIENTES_H

#include <utils/server.h> 
#include <utils/mensajes.h>
#include <pthread.h>
#include <commons/collections/list.h>
#include <stdbool.h>
#include "globales.h"

typedef struct {
    int socket;
    int id;
}t_data_cpu;


void* atender_cpu(void * arg);
void* atender_memory_stick(void* arg);
void enviar_resultado(t_codigo_operacion, t_confirmacion, int);
void* identificar_clientes(void*);

#endif