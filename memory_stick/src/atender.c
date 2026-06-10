#include "atender.h"

void* atender_kernel_memory(void* args) {
    while(true) {
        t_paquete* paquete = recibir_paquete(socket_kernel_memory);
        if(paquete == NULL) {
            log_error(logger, "Kernel Memory desconectado");
            break;
        }

        switch(paquete->codigo_operacion) {
            default:/*
                log_error(logger, "Operación desconocida del Kernel Memory");
                break;*/
        }

        liberar_paquete(paquete);
    }
    return NULL;
}

void* atender_cpu(void* args) {
    int socket_cpu = *(int*)args; //Porque recibe diferentes cpus
    while(true) {
        t_paquete* paquete = recibir_paquete(socket_cpu);
        if(paquete == NULL) {
            log_error(logger, "CPU desconectada");
            break;
        }

        switch(paquete->codigo_operacion) {
            case CPU_HANDSHAKE: {
                uint32_t id_cpu;
                leer_buffer(paquete->buffer, &id_cpu, sizeof(uint32_t));
                log_info(logger, "## CPU %d Conectada", id_cpu);
                break;
            }

            default:
                log_error(logger, "Operación desconocida de CPU");
                break;
        }

        liberar_paquete(paquete);
    }
}