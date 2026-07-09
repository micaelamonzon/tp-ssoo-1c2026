#include "atender.h"

//Lógica común de acceso a memoria, compartida entre Kernel Memory y CPU

static void enviar_error(int socket_destino){
    t_paquete* error = crear_paquete(ERROR);
    error->buffer = crear_buffer(0);
    enviar_paquete(error, socket_destino);
}

static void manejar_leer_mem(t_paquete* paquete, int socket_destino) {
    uint32_t direccion_fisica;
    uint32_t tamanio;
    leer_buffer(paquete->buffer, &direccion_fisica, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &tamanio, sizeof(uint32_t));

    if(!tamanio_valido(direccion_fisica, tamanio)) {
        log_error(logger, "Error: [Memory Stick] lectura supera rango de memoria (dir=%u, tam=%u)", direccion_fisica, tamanio);
        enviar_error(socket_destino);
        return;
    }

    t_paquete* paquete_lectura = leer_memoria(direccion_fisica, tamanio);
    log_info(logger, "Lectura de %u bytes en direccion %u", tamanio, direccion_fisica);
    enviar_paquete(paquete_lectura, socket_destino);
}

static void manejar_escribir_mem(t_paquete* paquete, int socket_destino) {
    uint32_t direccion_fisica;
    uint32_t tamanio;
    leer_buffer(paquete->buffer, &direccion_fisica, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &tamanio, sizeof(uint32_t));

    if(!tamanio_valido(direccion_fisica, tamanio)) {
        log_error(logger, "Error: [Memory Stick] escritura supera rango de memoria (dir=%u, tam=%u)", direccion_fisica, tamanio);
        enviar_error(socket_destino);
        return;
    }

    if(tamanio == 0) {
        t_paquete* paquete_escritura = escribir_memoria(direccion_fisica, NULL, 0);
        log_info(logger, "Escritura de %u bytes en direccion %u", tamanio, direccion_fisica);
        enviar_paquete(paquete_escritura, socket_destino);
        return;
    }

    void* datos = malloc(tamanio);
    if(datos == NULL) {
        log_error(logger, "Error: [Memory Stick] no se pudo reservar memoria para escritura (%u bytes)", tamanio);
        enviar_error(socket_destino);
        return;
    }
    leer_buffer(paquete->buffer, datos, tamanio);

    t_paquete* paquete_escritura = escribir_memoria(direccion_fisica, datos, tamanio);
    log_info(logger, "Escritura de %u bytes en direccion %u", tamanio, direccion_fisica);
    enviar_paquete(paquete_escritura, socket_destino);
    free(datos);
}

//Hilos de atención por conexión

void* atender_kernel_memory(void* args) {
    int socket_km = *(int*)args;

    while(true) {
        t_paquete* paquete = recibir_paquete(socket_km);
        if(paquete == NULL) {
            log_error(logger, "Kernel Memory desconectado");
            break;
        }

        bool conexion_valida = true;

        switch(paquete->codigo_operacion) {
            case LEER_MEM:
                manejar_leer_mem(paquete, socket_km);
                break;
            case ESCRIBIR_MEM:
                manejar_escribir_mem(paquete, socket_km);
                break;
            default:
                //Ahora sólo se corta esta conexión puntual
                log_error(logger, "Llegó un mensaje desconocido del Kernel Memory (op=%d). Cerrando conexión.", paquete->codigo_operacion);
                conexion_valida = false;
                break;
        }

        liberar_paquete(paquete);

        if(!conexion_valida) {
            break;
        }
    }

    close(socket_km);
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

        bool conexion_valida = true;

        switch(paquete->codigo_operacion) {
            case CPU_HANDSHAKE: {
                uint32_t id_cpu;
                leer_buffer(paquete->buffer, &id_cpu, sizeof(uint32_t));
                log_info(logger, "CPU %u conectada", id_cpu);
                break;
            }
            case LEER_MEM:
                manejar_leer_mem(paquete, socket_cpu);
                break;
            case ESCRIBIR_MEM:
                manejar_escribir_mem(paquete, socket_cpu);
                break;
            default:
                log_error(logger, "Llegó un mensaje desconocido del CPU (op=%d). Cerrando conexión.", paquete->codigo_operacion);
                conexion_valida = false;
                break;
        }

        liberar_paquete(paquete);

        if(!conexion_valida) {
            break;
        }
    }

    close(socket_cpu);
    return NULL;
}