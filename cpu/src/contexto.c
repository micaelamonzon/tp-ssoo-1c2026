#include "contexto.h"

t_contexto_cpu contexto_solicitar(int socket_kernel_memory, uint32_t pid) {
    t_contexto_cpu contexto;
    contexto.pid = pid;

    //Pedimos el contexto a Kernel Memory
    t_paquete* paquete = crear_paquete(SOLICITAR_CONTEXTO);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &pid, sizeof(uint32_t));
    enviar_paquete(paquete, socket_kernel_memory);
    liberar_paquete(paquete);

    //Se reciben los registros actualizados
    t_paquete* paquete_recibido = recibir_paquete(socket_kernel_memory);
    leer_buffer(paquete_recibido->buffer, &contexto.valores, sizeof(t_registros_cpu));
    liberar_paquete(paquete_recibido);

    //Inicializamos los registros
    registros_inicializar(contexto.registros, &contexto.valores);

    return contexto;
}

void contexto_enviar_interrupcion(int socket_kernel_scheduler, t_contexto_cpu* contexto) {
    t_paquete* paquete = crear_paquete(PROCESO_DESALOJADO);

    uint32_t tamano_buffer = sizeof(uint32_t) + sizeof(t_registros_cpu);
    paquete->buffer = crear_buffer(tamano_buffer);

    //Serializamos todo el contexto actual
    anadir_a_buffer(paquete->buffer, &(contexto->pid), sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &(contexto->valores), sizeof(t_registros_cpu));

    //Enviamos el contextp al Scheduler
    enviar_paquete(paquete, socket_kernel_scheduler);
    liberar_paquete(paquete);
}

void contexto_enviar_syscall(int socket_kernel_scheduler, t_contexto_cpu* contexto, t_instruccion op_code, char** parametros) {
    t_paquete* paquete = crear_paquete(obtener_cop_syscall(op_code));

    uint32_t tamano_total = sizeof(uint32_t); // Espacio para el PID

    switch(op_code) {
        case INST_SLEEP:
            tamano_total += sizeof(uint32_t);
            break;
        case INST_STDIN:
        case INST_STDOUT:
            tamano_total += sizeof(uint32_t) * 2;
            break;
        case INST_MUTEX_LOCK:
        case INST_MUTEX_UNLOCK:
        case INST_MUTEX_CREATE:
            tamano_total += sizeof(uint32_t) + strlen(parametros[1]) + 1;
            break;
        default:
            break;
    }

    //Se crea buffer con el tamaño exacto
    paquete->buffer = crear_buffer(tamano_total);
    anadir_a_buffer(paquete->buffer, &(contexto->pid), sizeof(uint32_t));

    switch(op_code) {
        case INST_SLEEP: {
            uint32_t tiempo = (uint32_t)atoi(parametros[1]);
            anadir_a_buffer(paquete->buffer, &tiempo, sizeof(uint32_t));
            break;
        }
        case INST_STDIN:
        case INST_STDOUT: {
            uint32_t direccion = (uint32_t)atoi(parametros[1]);
            uint32_t tamanio   = (uint32_t)atoi(parametros[2]);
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
        default:
            break;
    }

    enviar_paquete(paquete, socket_kernel_scheduler);
    liberar_paquete(paquete);
}

void contexto_actualizar_en_memoria(int socket_kernel_memory, t_contexto_cpu* contexto) {
    t_paquete* paquete = crear_paquete(ACTUALIZAR_CONTEXTO); 
    
    paquete->buffer = crear_buffer(sizeof(uint32_t) + sizeof(t_registros_cpu));
    anadir_a_buffer(paquete->buffer, &(contexto->pid), sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &(contexto->valores), sizeof(t_registros_cpu));
    
    enviar_paquete(paquete, socket_kernel_memory);
    liberar_paquete(paquete);
}