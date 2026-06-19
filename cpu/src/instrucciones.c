#include "instrucciones.h"

static const t_mapeo_instruccion tabla_instrucciones[] = {
    {"SET", INST_SET}, {"SUM", INST_SUM}, {"SUB", INST_SUB},
    {"JNZ", INST_JNZ}, {"NOOP", INST_NOOP}, {"EXIT", INST_EXIT},
    {"STDIN", INST_STDIN}, {"STDOUT", INST_STDOUT}, {"SLEEP", INST_SLEEP},
    {"MUTEX_CREATE", INST_MUTEX_CREATE}, {"MUTEX_LOCK", INST_MUTEX_LOCK},
    {"MUTEX_UNLOCK", INST_MUTEX_UNLOCK}, {"INIT_PROC", INST_INIT_PROC},
    {"MOV_IN", INST_MOV_IN}, {"MOV_OUT", INST_MOV_OUT},
    {"COPY_MEM", INST_COPY_MEM}, {"MEM_ALLOC", INST_MEM_ALLOC},
    {"MEM_FREE", INST_MEM_FREE}
};

t_instruccion decode_op(char* op) {
    size_t num_instrucciones = sizeof(tabla_instrucciones) / sizeof(tabla_instrucciones[0]);
    for (size_t i = 0; i < num_instrucciones; i++) {
        if (strcmp(op, tabla_instrucciones[i].nombre) == 0) {
            return tabla_instrucciones[i].op_code;
        }
    }
    return INST_UNKNOWN;
}

bool es_syscall(t_instruccion op_code) {
    return obtener_cop_syscall(op_code) != PROCESO_DESALOJADO;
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

static bool traducir(t_contexto_cpu* contexto, uint32_t dir_logica, uint32_t tamano, t_resultado_traduccion* traduccion, const char* instruccion) {
    *traduccion = mmu_traducir(dir_logica, tamano, contexto->tabla_segmentos);
    if (traduccion->seg_fault) {
        log_error(logger, "PID: %u - Segmentation Fault en %s - Dir Lógica: %u", contexto->pid, instruccion, dir_logica);
        contexto->seg_fault = true;
        return false;
    }
    return true;
}

static uint32_t op_sum(uint32_t a, uint32_t b) { return a + b; }
static uint32_t op_sub(uint32_t a, uint32_t b) { return a - b; }

static void ejecutar_operacion(t_contexto_cpu* contexto, char** parametros, uint32_t (*operacion)(uint32_t, uint32_t)) {
    uint32_t reg1 = registros_leer(contexto->registros, parametros[1]);
    uint32_t reg2 = registros_leer(contexto->registros, parametros[2]);
    registros_escribir(contexto->registros, parametros[1], operacion(reg1, reg2));
}

void ejecutar_instruccion(t_instruccion op_code, char** parametros, t_contexto_cpu* contexto, t_params_io* params_io) {
    switch(op_code) {
        case INST_NOOP:
            break;
        case INST_SET: {
            uint32_t valor = atoi(parametros[2]);
            registros_escribir(contexto->registros, parametros[1], valor);
            break;
        }
        case INST_SUM:
            ejecutar_operacion(contexto, parametros, op_sum);
            break;
        case INST_SUB:
            ejecutar_operacion(contexto, parametros, op_sub);
            break;
        case INST_JNZ: {
            uint32_t reg = registros_leer(contexto->registros, parametros[1]);
            if(reg != 0) {
                uint32_t nuevo_pc = atoi(parametros[2]);
                registros_escribir(contexto->registros, "PC", nuevo_pc);
            }
            break;
        }
        case INST_MOV_IN: {
            char* reg_destino = parametros[1];
            uint32_t dir_logica = registros_leer(contexto->registros, "SI");
            uint32_t tamano_acceso = registros_obtener_tamano(contexto->registros, reg_destino);

            t_resultado_traduccion traduccion;
            if (!traducir(contexto, dir_logica, tamano_acceso, &traduccion, "MOV_IN")) {
                break;
            }

            void* valor_leido = leer_de_memoria(traduccion.dir_fisica, tamano_acceso, lista_data_memory_sticks, &mutex_lista_memory_sticks);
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
            char* reg_origen = parametros[1];
            uint32_t dir_logica = registros_leer(contexto->registros, "DI");
            uint32_t tamano_acceso = registros_obtener_tamano(contexto->registros, reg_origen);

            t_resultado_traduccion traduccion;
            if (!traducir(contexto, dir_logica, tamano_acceso, &traduccion, "MOV_OUT")) {
                break;
            }

            uint32_t valor = registros_leer(contexto->registros, reg_origen);
            escribir_en_memoria(traduccion.dir_fisica, &valor, tamano_acceso, lista_data_memory_sticks, &mutex_lista_memory_sticks);
            log_info(logger, "PID: %u - Acción: ESCRIBIR - Dirección Física: %u - Valor: %u", contexto->pid, traduccion.dir_fisica, valor);
            break;
        }
        case INST_COPY_MEM: {
            char* reg_tamano = parametros[1];
            uint32_t tamano = registros_leer(contexto->registros, reg_tamano);
            uint32_t dir_origen  = registros_leer(contexto->registros, "SI");
            uint32_t dir_destino = registros_leer(contexto->registros, "DI");

            t_resultado_traduccion trad_origen, trad_destino;
            if (!traducir(contexto, dir_origen, tamano, &trad_origen, "COPY_MEM (Origen)") ||
                !traducir(contexto, dir_destino, tamano, &trad_destino, "COPY_MEM (Destino)")) {
                break;
            }

            void* buffer = leer_de_memoria(trad_origen.dir_fisica, tamano, lista_data_memory_sticks, &mutex_lista_memory_sticks);
            if(buffer == NULL) {
                log_error(logger, "PID: %u - Error al leer en COPY_MEM", contexto->pid);
                break;
            }
            escribir_en_memoria(trad_destino.dir_fisica, buffer, tamano, lista_data_memory_sticks, &mutex_lista_memory_sticks);
            free(buffer);

            log_info(logger, "PID: %u - Acción: LEER - Dirección Física: %u - Valor: %u bytes", contexto->pid, trad_origen.dir_fisica, tamano);
            log_info(logger, "PID: %u - Acción: ESCRIBIR - Dirección Física: %u - Valor: %u bytes", contexto->pid, trad_destino.dir_fisica, tamano);
            break;
        }
        case INST_STDOUT:
        case INST_STDIN: {
            uint32_t dir_logica = registros_leer(contexto->registros, parametros[1]);
            uint32_t tamanio = registros_leer(contexto->registros, parametros[2]);

            t_resultado_traduccion traduccion;
            if (!traducir(contexto, dir_logica, tamanio, &traduccion, parametros[0])) {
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
        case INST_EXIT:
            break;
        default:
            log_error(logger, "PID: %u - Instrucción desconocida: %s", contexto->pid, parametros[0]);
            break;
    }
}