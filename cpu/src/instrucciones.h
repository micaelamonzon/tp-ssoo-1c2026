#ifndef INSTRUCCIONES_H
#define INSTRUCCIONES_H

#include <stdbool.h>
#include <string.h>
#include <utils/mensajes.h>
#include "registros.h"
#include "manejar_contexto.h"
#include <utils/contexto.h>
#include "mmu.h"
#include <utils/acceso_memoria.h>

extern t_log* logger;

typedef struct t_contexto_cpu t_contexto_cpu; 

typedef struct t_params_io {
    uint32_t dir_fisica;
    uint32_t tamanio;
} t_params_io;

typedef enum t_instruccion {
    INST_SET,
    INST_SUM,
    INST_SUB,
    INST_JNZ,
    INST_NOOP,
    INST_EXIT,
    INST_STDIN,
    INST_STDOUT,
    INST_SLEEP,
    INST_MUTEX_CREATE,
    INST_MUTEX_LOCK,
    INST_MUTEX_UNLOCK,
    INST_INIT_PROC,
    INST_MOV_IN,
    INST_MOV_OUT,
    INST_COPY_MEM,
    INST_MEM_ALLOC,
    INST_MEM_FREE,
    INST_UNKNOWN
} t_instruccion;

//Estructura interna para el diccionario de instrucciones
typedef struct {
    const char* nombre;
    t_instruccion op_code;
} t_mapeo_instruccion;

t_instruccion decode_op(char*);
bool es_syscall(t_instruccion);
t_codigo_operacion obtener_cop_syscall(t_instruccion);
void ejecutar_instruccion(t_instruccion, char**, t_contexto_cpu*, t_params_io*);

#endif