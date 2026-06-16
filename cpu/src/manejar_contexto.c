#include "manejar_contexto.h"

t_contexto_cpu contexto_solicitar(uint32_t pid) {
    t_contexto_cpu contexto;
    contexto.pid = pid;
    contexto.tabla_segmentos = NULL;

    //Pedimos el contexto a Kernel Memory
    t_paquete* paquete = crear_paquete(SOLICITAR_CONTEXTO);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &pid, sizeof(uint32_t));
    enviar_paquete(paquete, socket_kernel_memory);
    liberar_paquete(paquete);

    //Se reciben los registros y la tabla de segmentos
    t_paquete* paquete_recibido = recibir_paquete(socket_kernel_memory);
    leer_paquete_registros(paquete_recibido, &(contexto.valores));
    contexto.tabla_segmentos = leer_paquete_tabla_segmentos(paquete_recibido);

    liberar_paquete(paquete_recibido);

    return contexto;
}

//Se libera tabla de segmentos sino en cada ciclo de instrucción acumula un leak en el heap
void liberar_tabla_segmentos(t_contexto_cpu* contexto) {
    if(contexto->tabla_segmentos != NULL) {
        list_destroy_and_destroy_elements(contexto->tabla_segmentos, free);
        contexto->tabla_segmentos = NULL;
    }
}

void contexto_enviar(t_contexto_cpu* contexto, t_codigo_operacion motivo) {
    t_paquete* paquete = crear_paquete(motivo);
    paquete->buffer = crear_buffer(sizeof(uint32_t) + sizeof(t_registros_cpu));

    anadir_a_buffer(paquete->buffer, &(contexto->pid), sizeof(uint32_t));
    aniadir_paquete_registros(paquete, &(contexto->valores));

    enviar_paquete(paquete, socket_kernel_scheduler);
    liberar_paquete(paquete);
}

void contexto_enviar_interrupcion(t_contexto_cpu* contexto) {
    contexto_enviar_basico(contexto, PROCESO_DESALOJADO);
}

void contexto_enviar_seg_fault(t_contexto_cpu* contexto) {
    contexto_enviar_basico(contexto, SEG_FAULT);
}

void contexto_enviar_syscall(t_contexto_cpu* contexto, t_instruccion op_code, char** parametros) {
    t_paquete* paquete = crear_paquete(obtener_cop_syscall(op_code));

    uint32_t tamano_total = sizeof(uint32_t) + calcular_tamano_instruccion(op_code, parametros);

    paquete->buffer = crear_buffer(tamano_total);
    anadir_a_buffer(paquete->buffer, &(contexto->pid), sizeof(uint32_t));
    serializar_instruccion(paquete, op_code, parametros, contexto);

    enviar_paquete(paquete, socket_kernel_scheduler);
    liberar_paquete(paquete);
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

void serializar_instruccion(t_paquete* paquete, t_instruccion op_code, char** parametros, t_contexto_cpu* contexto) {
    switch(op_code) {
        case INST_SLEEP: {
            uint32_t tiempo = (uint32_t)atoi(parametros[1]);
            anadir_a_buffer(paquete->buffer, &tiempo, sizeof(uint32_t));
            break;
        }
        case INST_STDIN:
        case INST_STDOUT: {
            uint32_t direccion = registros_leer(contexto->registros, parametros[1]);
            uint32_t tamanio = registros_leer(contexto->registros, parametros[2]);
            anadir_a_buffer(paquete->buffer, &direccion, sizeof(uint32_t));
            anadir_a_buffer(paquete->buffer, &tamanio, sizeof(uint32_t));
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
    aniadir_paquete_registros(paquete, &(contexto->valores));
    
    enviar_paquete(paquete, socket_kernel_memory);
    liberar_paquete(paquete);
}