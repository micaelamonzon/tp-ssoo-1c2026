#ifndef CONTEXTO_H
#define CONTEXTO_H

#include <stdint.h>
#include <utils/mensajes.h>
#include "registros.h"
#include "contexto.h"
#include <utils/contexto.h>
#include "instrucciones.h"
#include "globals.h"

typedef enum t_instruccion t_instruccion;
typedef struct {
    uint32_t pid;
    t_registros_cpu valores;
    t_registro registros[CANT_REGISTROS];
} t_contexto_cpu;

t_contexto_cpu contexto_solicitar(int, uint32_t);
void contexto_enviar_interrupcion(int, t_contexto_cpu*);
void contexto_enviar_syscall(int, t_contexto_cpu*, t_instruccion, char**);
void contexto_actualizar_en_memoria(int, t_contexto_cpu*);

#endif