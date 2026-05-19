#include "instrucciones.h"

t_instruccion decode_op(char* op) {
    if (strcmp(op, "SET") == 0) return INST_SET;
    if (strcmp(op, "SUM") == 0) return INST_SUM;
    if (strcmp(op, "SUB") == 0) return INST_SUB;
    if (strcmp(op, "JNZ") == 0) return INST_JNZ;
    if (strcmp(op, "NOOP") == 0) return INST_NOOP;
    if (strcmp(op, "EXIT") == 0) return INST_EXIT;
    if (strcmp(op, "STDIN") == 0) return INST_STDIN;
    if (strcmp(op, "STDOUT") == 0) return INST_STDOUT;
    if (strcmp(op, "SLEEP") == 0) return INST_SLEEP;
    if (strcmp(op, "MUTEX_CREATE") == 0) return INST_MUTEX_CREATE;
    if (strcmp(op, "MUTEX_LOCK") == 0) return INST_MUTEX_LOCK;
    if (strcmp(op, "MUTEX_UNLOCK") == 0) return INST_MUTEX_UNLOCK;
    if (strcmp(op, "INIT_PROC") == 0) return INST_INIT_PROC;
    return INST_UNKNOWN;
}

bool es_syscall(t_instruccion op_code) {
    return op_code == INST_EXIT || 
           op_code == INST_STDOUT || 
           op_code == INST_STDIN ||
           op_code == INST_SLEEP ||
           op_code == INST_MUTEX_CREATE ||
           op_code == INST_MUTEX_LOCK ||
           op_code == INST_MUTEX_UNLOCK ||
           op_code == INST_INIT_PROC;
}

t_codigo_operacion obtener_cop_syscall(t_instruccion op) {
    switch(op) {
        case INST_EXIT: return EXIT;
        case INST_STDIN: return STDIN;
        case INST_STDOUT: return STDOUT;
        case INST_SLEEP: return SLEEP;
        case INST_MUTEX_CREATE: return MUTEX_CREATE;
        case INST_MUTEX_LOCK: return MUTEX_LOCK;
        case INST_MUTEX_UNLOCK: return MUTEX_UNLOCK;
        case INST_INIT_PROC: return INIT_PROC;
        default: return PROCESO_DESALOJADO;
    }
}

void ejecutar_instruccion(t_instruccion op_code, char** parametros, t_contexto_cpu* ctx) {
    switch (op_code) {
        case INST_SET: {
            uint32_t valor = atoi(parametros[2]);
            registros_escribir(ctx->registros, parametros[1], valor);
            break;
        }
        case INST_SUM: {
            uint32_t reg1 = registros_read(ctx->registros, parametros[1]);
            uint32_t reg2 = registros_read(ctx->registros, parametros[2]);
            registros_escribir(ctx->registros, parametros[1], reg1 + reg2);
            break;
        }
        case INST_SUB: {
            uint32_t reg1 = registros_read(ctx->registros, parametros[1]);
            uint32_t reg2 = registros_read(ctx->registros, parametros[2]);
            registros_escribir(ctx->registros, parametros[1], reg1 - reg2);
            break;
        }
        case INST_JNZ: {
            uint32_t reg = registros_read(ctx->registros, parametros[1]);
            if (reg != 0) {
                uint32_t nuevo_pc = atoi(parametros[2]);
                registros_escribir(ctx->registros, "PC", nuevo_pc);
            }
            break;
        }
        case INST_NOOP:
            //No hace nada, solo consume ciclo
            break;
        case INST_EXIT:
        case INST_STDIN:
        case INST_STDOUT:
        case INST_SLEEP:
        case INST_MUTEX_CREATE:
        case INST_MUTEX_LOCK:
        case INST_MUTEX_UNLOCK:
        case INST_INIT_PROC:
            //Las maneja el ciclo de instrucción como desalojos/syscalls
            break;
        default:
            //Logear instrucción desconocida por seguridad
            break;
    }
}