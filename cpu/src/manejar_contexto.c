#include "manejar_contexto.h"

t_contexto_cpu obtener_contexto_inicial(uint32_t pid) {
    contexto_solicitar(pid);
    sem_wait(&sem_contexto);

    pthread_mutex_lock(&mutex_contexto);
    t_contexto_cpu contexto = contexto_recibido;
    contexto_recibido.tabla_segmentos = NULL;
    pthread_mutex_unlock(&mutex_contexto);

    contexto.pid = pid;
    return contexto;
}

void contexto_solicitar(uint32_t pid) {
    t_paquete* paquete = crear_paquete_con_pid(SOLICITAR_CONTEXTO, pid);
    enviar_paquete(paquete, socket_kernel_memory);
}

void contexto_enviar(t_contexto_cpu* contexto, t_codigo_operacion motivo) {
    t_paquete* paquete = crear_paquete_con_pid(motivo, contexto->pid);
    enviar_paquete(paquete, socket_kernel_scheduler);
}

void contexto_enviar_interrupcion(t_contexto_cpu* contexto) {
    contexto_enviar(contexto, PROCESO_DESALOJADO);
}

void contexto_enviar_seg_fault(t_contexto_cpu* contexto) {
    contexto_enviar(contexto, SEG_FAULT);
}

void contexto_enviar_syscall(t_contexto_cpu* contexto, t_instruccion op_code, char** parametros, t_params_io* params_io) {
    t_paquete* paquete = crear_paquete(obtener_cop_syscall(op_code));

    uint32_t tamano_total = sizeof(uint32_t) + calcular_tamano_instruccion(op_code, parametros);

    paquete->buffer = crear_buffer(tamano_total);
    anadir_a_buffer(paquete->buffer, &(contexto->pid), sizeof(uint32_t));
    serializar_instruccion(paquete, op_code, parametros, contexto, params_io);

    enviar_paquete(paquete, socket_kernel_scheduler);
}

uint32_t calcular_tamano_instruccion(t_instruccion op_code, char** parametros) {
    switch(op_code) {
        case INST_SLEEP:
            return sizeof(uint32_t);
        case INST_STDIN:
        case INST_STDOUT:
            return sizeof(uint32_t) * 2;
        case INST_MUTEX_LOCK:
        case INST_MUTEX_UNLOCK:
        case INST_MUTEX_CREATE:
            return sizeof(uint32_t) + strlen(parametros[1]) + 1;
        case INST_INIT_PROC:
            return sizeof(uint32_t) + strlen(parametros[1]) + 1 + sizeof(uint32_t);
        case INST_MEM_ALLOC:
            return sizeof(uint32_t) * 2;
        case INST_MEM_FREE:
            return sizeof(uint32_t);
        default:
            return 0;
    }
}

void serializar_instruccion(t_paquete* paquete, t_instruccion op_code, char** parametros, t_contexto_cpu* contexto, t_params_io* params_io) {
    switch(op_code) {
        case INST_SLEEP: {
            uint32_t tiempo = (uint32_t)atoi(parametros[1]);
            anadir_a_buffer(paquete->buffer, &tiempo, sizeof(uint32_t));
            break;
        }
        case INST_STDIN:
        case INST_STDOUT: {
            anadir_a_buffer(paquete->buffer, &params_io->dir_fisica, sizeof(uint32_t));
            anadir_a_buffer(paquete->buffer, &params_io->tamanio, sizeof(uint32_t));
            break;
        }
        case INST_MUTEX_LOCK:
        case INST_MUTEX_UNLOCK:
        case INST_MUTEX_CREATE: {
            char* nombre = parametros[1];
            uint32_t largo = strlen(nombre) + 1;
            anadir_a_buffer(paquete->buffer, &largo, sizeof(uint32_t));
            anadir_a_buffer(paquete->buffer, nombre, largo);
            break;
        }
        case INST_INIT_PROC: {
            char* archivo = parametros[1];
            uint32_t prioridad = (uint32_t)atoi(parametros[2]);
            uint32_t largo = strlen(archivo) + 1;
            anadir_a_buffer(paquete->buffer, &largo, sizeof(uint32_t));
            anadir_a_buffer(paquete->buffer, archivo, largo);
            anadir_a_buffer(paquete->buffer, &prioridad, sizeof(uint32_t));
            break;
        }
        case INST_MEM_ALLOC: {
            uint32_t id_segmento = (uint32_t)atoi(parametros[1]);
            uint32_t tamanio = (uint32_t)atoi(parametros[2]);
            anadir_a_buffer(paquete->buffer, &id_segmento, sizeof(uint32_t));
            anadir_a_buffer(paquete->buffer, &tamanio, sizeof(uint32_t));
            break;
        }
        case INST_MEM_FREE: {
            uint32_t id_segmento = (uint32_t)atoi(parametros[1]);
            anadir_a_buffer(paquete->buffer, &id_segmento, sizeof(uint32_t));
            break;
        }
        default:
            break;
    }
}

void contexto_actualizar_en_memoria(t_contexto_cpu* contexto) {
    t_paquete* paquete = crear_paquete(ACTUALIZAR_CONTEXTO); 
    paquete->buffer = crear_buffer(sizeof(uint32_t) + sizeof(t_registros_cpu));


    anadir_a_buffer(paquete->buffer, &(contexto->pid), sizeof(uint32_t));
    anadir_paquete_registros(paquete, &(contexto->valores));
    
    log_debug(logger, "PID <%d>:Se envía Solicitud para actualizar contexto.", contexto->pid);

    enviar_paquete(paquete, socket_kernel_memory);
}