#include "atender.h"

//TODO: esta copy pasteado, habría que fijarse si se necesita cambiar algo, sino se puede abstraer en otra función
void* atender_kernel_memory(void* args) {
    while(true) {
        t_paquete* paquete = recibir_paquete(socket_kernel_memory);
        if(paquete == NULL) {
            log_error(logger, "Kernel Memory desconectado");
            break;
        }

        switch(paquete->codigo_operacion) {
            case LEER_MEM: {
                uint32_t direccion_fisica;
                uint32_t tamanio;
                leer_buffer(paquete->buffer, &direccion_fisica, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &tamanio, sizeof(uint32_t));

                if(!tamanio_valido(direccion_fisica, tamanio)) {
                    log_error(logger, "Error: [Memory Stick] lectura supera rango de memoria");
                    t_paquete* error = crear_paquete(ERROR);
                    error->buffer = crear_buffer(0);
                    enviar_paquete(error, socket_kernel_memory);
                    liberar_paquete(error);
                    break;
                }

                t_paquete* paquete_lectura = leer_memoria(socket_kernel_memory, direccion_fisica, tamanio);

                log_info(logger, "Lectura de %u bytes", tamanio);
                enviar_paquete(paquete_lectura, socket_kernel_memory);
                liberar_paquete(paquete_lectura);
                break;
            }
            case ESCRIBIR_MEM: {
                uint32_t direccion_fisica;
                uint32_t tamanio;
                leer_buffer(paquete->buffer, &direccion_fisica, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &tamanio, sizeof(uint32_t));
                void* datos = malloc(tamanio);
                leer_buffer(paquete->buffer, datos, tamanio);

                if(!tamanio_valido(direccion_fisica, tamanio)) {
                    log_error(logger, "Error: [Memory Stick] escritura supera rango de memoria");
                    t_paquete* error = crear_paquete(ERROR);
                    error->buffer = crear_buffer(0);
                    enviar_paquete(error, socket_kernel_memory);
                    liberar_paquete(error);
                    free(datos);
                    break;
                }

                t_paquete* paquete_escritura = escribir_memoria(socket_kernel_memory, direccion_fisica, datos, tamanio);

                log_info(logger, "Escritura de %u bytes", tamanio);
                enviar_paquete(paquete_escritura, socket_kernel_memory);
                liberar_paquete(paquete_escritura);
                free(datos);
                break;
            }
            default:
                log_error(logger, "Operación desconocida del Kernel Memory");
                break;
        }

        liberar_paquete(paquete);
    }
    return NULL;
}

void* atender_cpu(void* args) {
    int socket_cpu = *(int*)args; //Porque recibe diferentes cpus
    free(args);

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
                log_info(logger, "CPU %d Conectada", id_cpu);
                break;
            }
            case LEER_MEM: {
                uint32_t direccion_fisica;
                uint32_t tamanio;
                leer_buffer(paquete->buffer, &direccion_fisica, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &tamanio, sizeof(uint32_t));

                if(!tamanio_valido(direccion_fisica, tamanio))
                {
                    log_error(logger, "Error: [Memory Stick] lectura supera rango de memoria");
                    t_paquete* error = crear_paquete(ERROR);
                    error->buffer = crear_buffer(0);
                    enviar_paquete(error, socket_cpu);
                    liberar_paquete(error);
                    break;
                }
                
                t_paquete* paquete_lectura = leer_memoria(socket_cpu, direccion_fisica, tamanio);
                
                log_info(logger, "Lectura de %u bytes", tamanio);
                enviar_paquete(paquete_lectura, socket_cpu);

                liberar_paquete(paquete_lectura);
                break;
            }
            case ESCRIBIR_MEM: {
                uint32_t direccion_fisica;
                uint32_t tamanio; //Porque size_t depende de la arquitectura
                leer_buffer(paquete->buffer, &direccion_fisica, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &tamanio, sizeof(uint32_t));
                void* datos = malloc(tamanio);
                leer_buffer(paquete->buffer, datos, tamanio);

                if(!tamanio_valido(direccion_fisica, tamanio))
                {
                    log_error(logger, "Error: [Memory Stick] escritura supera rango de memoria");
                    t_paquete* error = crear_paquete(ERROR);
                    error->buffer = crear_buffer(0);
                    enviar_paquete(error, socket_cpu);
                    liberar_paquete(error);
                    free(datos);
                    break;
                }
                
                t_paquete* paquete_escritura = escribir_memoria(socket_cpu, direccion_fisica, datos, tamanio);
                
                log_info(logger, "Escritura de %u bytes", tamanio);
                enviar_paquete(paquete_escritura, socket_cpu);
                liberar_paquete(paquete_escritura);
                free(datos);
                break;
            }
            default:
                log_error(logger, "Operación desconocida de CPU");
                break;
        }

        liberar_paquete(paquete);
    }
}