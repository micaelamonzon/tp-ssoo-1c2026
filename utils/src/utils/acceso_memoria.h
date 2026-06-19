#ifndef ACCESO_MEMORIA_H
#define ACCESO_MEMORIA_H

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "mensajes.h"
#include "manejo_sticks.h"
#include <commons/collections/list.h>

extern t_log* logger;

typedef enum {
    MEM_LEER,
    MEM_ESCRIBIR
} t_op_memoria;

void* leer_de_memoria(uint32_t, uint32_t, t_list*, pthread_mutex_t*);
bool escribir_en_memoria(uint32_t, void*, uint32_t, t_list*, pthread_mutex_t*);

#endif