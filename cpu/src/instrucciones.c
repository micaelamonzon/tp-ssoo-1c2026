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
    if (strcmp(op, "MOV_IN") == 0) return INST_MOV_IN;
    if (strcmp(op, "MOV_OUT") == 0) return INST_MOV_OUT;
    if (strcmp(op, "COPY_MEM") == 0) return INST_COPY_MEM;
    if (strcmp(op, "MEM_ALLOC") == 0) return INST_MEM_ALLOC;
    if (strcmp(op, "MEM_FREE") == 0) return INST_MEM_FREE;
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
           op_code == INST_INIT_PROC ||
           op_code == INST_MEM_ALLOC ||
           op_code == INST_MEM_FREE;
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
        case INST_MEM_ALLOC: return MEM_ALLOC;
        case INST_MEM_FREE: return MEM_FREE;
        default: return PROCESO_DESALOJADO;
    }
}

void ejecutar_instruccion(t_instruccion op_code, char** parametros, t_contexto_cpu* contexto, t_params_io* params_io) {
    switch(op_code) {
        case INST_NOOP: //No hace nada, solo consume ciclo
            break;
        case INST_SET: {
            uint32_t valor = atoi(parametros[2]);
            registros_escribir(contexto->registros, parametros[1], valor);
            break;
        }
        case INST_SUM: {
            uint32_t reg1 = registros_leer(contexto->registros, parametros[1]);
            uint32_t reg2 = registros_leer(contexto->registros, parametros[2]);
            registros_escribir(contexto->registros, parametros[1], reg1 + reg2);
            break;
        }
        case INST_SUB: {
            uint32_t reg1 = registros_leer(contexto->registros, parametros[1]);
            uint32_t reg2 = registros_leer(contexto->registros, parametros[2]);
            registros_escribir(contexto->registros, parametros[1], reg1 - reg2);
            break;
        }
        case INST_JNZ: {
            uint32_t reg = registros_leer(contexto->registros, parametros[1]);
            if(reg != 0) {
                uint32_t nuevo_pc = atoi(parametros[2]);
                registros_escribir(contexto->registros, "PC", nuevo_pc);
            }
            break;
        }
        case INST_MOV_IN: {
            //MOV_IN (Registro Datos): Lee de la dir lógica en SI y guarda en el registro
            char* reg_destino = parametros[1];
            uint32_t dir_logica = registros_leer(contexto->registros, "SI");
            uint32_t tamano_acceso = registros_obtener_tamano(contexto->registros, reg_destino);

            t_resultado_traduccion traduccion = mmu_traducir(dir_logica, tamano_acceso, contexto->tabla_segmentos);
            if(traduccion.seg_fault) {
                log_error(logger, "PID: %u - Segmentation Fault en MOV_IN - Dir Lógica: %u", contexto->pid, dir_logica);
                contexto->seg_fault = true;
                break;
            }

            void* valor_leido = leer_de_memoria(traduccion.dir_fisica, tamano_acceso);
            if(valor_leido == NULL) {
                log_error(logger, "PID: %u - Error al leer memoria física: %u", contexto->pid, traduccion.dir_fisica);
                break;
            }

            uint32_t valor_final = 0;
            memcpy(&valor_final, valor_leido, tamano_acceso);
            free(valor_leido);

            registros_escribir(contexto->registros, reg_destino, valor_final);
            log_info(logger, "PID: %u - Acción: LEER - Dirección Física: %u - Valor: %u", contexto->pid, traduccion.dir_fisica, valor_final);
            break;
        }
        case INST_MOV_OUT: {
            //MOV_OUT (Registro Datos): Escribe el valor del registro en la dir lógica en DI
            char* reg_origen = parametros[1];
            uint32_t dir_logica = registros_leer(contexto->registros, "DI");
            uint32_t tamano_acceso = registros_obtener_tamano(contexto->registros, reg_origen);

            t_resultado_traduccion traduccion = mmu_traducir(dir_logica, tamano_acceso, contexto->tabla_segmentos);
            if(traduccion.seg_fault) {
                log_error(logger, "PID: %u - Segmentation Fault en MOV_OUT - Dir Lógica: %u", contexto->pid, dir_logica);
                contexto->seg_fault = true;
                break;
            }

            uint32_t valor = registros_leer(contexto->registros, reg_origen);
            escribir_en_memoria(traduccion.dir_fisica, &valor, tamano_acceso);
            log_info(logger, "PID: %u - Acción: ESCRIBIR - Dirección Física: %u - Valor: %u", contexto->pid, traduccion.dir_fisica, valor);
            break;
        }
        case INST_COPY_MEM: {
            //COPY_MEM (Registro Tamaño): Copia N bytes desde SI hacia DI
            char* reg_tamano = parametros[1];
            uint32_t tamano = registros_leer(contexto->registros, reg_tamano);
            uint32_t dir_origen  = registros_leer(contexto->registros, "SI");
            uint32_t dir_destino = registros_leer(contexto->registros, "DI");

            t_resultado_traduccion trad_origen = mmu_traducir(dir_origen, tamano, contexto->tabla_segmentos);
            t_resultado_traduccion trad_destino = mmu_traducir(dir_destino, tamano, contexto->tabla_segmentos);

            if(trad_origen.seg_fault || trad_destino.seg_fault) {
                log_error(logger, "PID: %u - Segmentation Fault en COPY_MEM", contexto->pid);
                contexto->seg_fault = true;
                break;
            }

            void* buffer = leer_de_memoria(trad_origen.dir_fisica, tamano);
            if(buffer == NULL) {
                log_error(logger, "PID: %u - Error al leer en COPY_MEM", contexto->pid);
                break;
            }
            escribir_en_memoria(trad_destino.dir_fisica, buffer, tamano);
            free(buffer);

            log_info(logger, "PID: %u - Acción: LEER - Dirección Física: %u - Valor: %u bytes", contexto->pid, trad_origen.dir_fisica, tamano);
            log_info(logger, "PID: %u - Acción: ESCRIBIR - Dirección Física: %u - Valor: %u bytes", contexto->pid, trad_destino.dir_fisica, tamano);
            break;
        }
        case INST_STDOUT:
        case INST_STDIN: {
            //No las ejectuta simplemente pasa la dirección lógica a física
            uint32_t dir_logica = registros_leer(contexto->registros, parametros[1]);
            uint32_t tamanio = registros_leer(contexto->registros, parametros[2]);

            t_resultado_traduccion traduccion = mmu_traducir(dir_logica, tamanio, contexto->tabla_segmentos);
            if(traduccion.seg_fault) {
                log_error(logger, "PID: %u - Segmentation Fault en %s - Dir Lógica: %u", contexto->pid, parametros[0], dir_logica);
                contexto->seg_fault = true;
                break;
            }
            
            params_io->dir_fisica = traduccion.dir_fisica;
            params_io->tamanio = tamanio;
            break;
        }
        case INST_MUTEX_CREATE:
        case INST_MUTEX_LOCK:
        case INST_MUTEX_UNLOCK:
        case INST_MEM_ALLOC:
        case INST_MEM_FREE:
        case INST_SLEEP:
        case INST_INIT_PROC:
        case INST_EXIT: //Las maneja el ciclo de instrucción como desalojos/syscalls
            break;
        default:
            log_error(logger, "PID: %u - Instrucción desconocida: %s", contexto->pid, parametros[0]);
            break;
    }
}