#ifndef INSTRUCCIONES_H
#define INSTRUCCIONES_H

#include <stdbool.h>
#include <utils/mensajes.h>
#include "ciclo.h"

typedef enum {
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

t_instruccion decode_op(char* op);
bool es_syscall(t_instruccion op_code);
t_codigo_operacion obtener_cop_syscall(t_instruccion op);
void ejecutar_instruccion(t_instruccion op_code, char** parametros, t_contexto_cpu* ctx);

#endif