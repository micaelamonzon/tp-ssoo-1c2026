#ifndef CICLO_H
#define CICLO_H

#include <utils/mensajes.h>
#include <stdint.h>
#include "registros.h"

t_log* logger;

typedef struct {
    t_registros_cpu valores;
    t_registro registros[CANT_REGISTROS];
} t_contexto_cpu;

t_contexto_cpu contexto(int, uint32_t);
char* fetch(int, uint32_t, uint32_t);
char* extraer_buffer(t_buffer*);

#endif