#include "main.h"

/*
void conexion_kernel_scheduler() {
    socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    if (socket_kernel_scheduler == -1) {
        log_error(logger, "No se pudo conectar al Kernel Scheduler");
        exit(EXIT_FAILURE);
    }

    t_paquete* paquete_hs = crear_paquete(CPU_HANDSHAKE);
    t_buffer* buffer_hs = crear_buffer(sizeof(int32_t));

    anadir_a_buffer(buffer_hs, &id_cpu, sizeof(int32_t));

    paquete_hs->buffer = buffer_hs;

    void* handshake = malloc(sizeof(int8_t)+sizeof(int32_t)+paquete_hs->buffer->size); //CodOp + Valor SizeBuffer + Size buffer
    int offset = 0;
    memcpy(handshake + offset , &(paquete_hs->codigo_operacion), sizeof(int8_t));
    offset += sizeof(int8_t);
    memcpy(handshake + offset , &(paquete_hs->buffer->size), sizeof(int32_t));
    offset += sizeof(int32_t);    
    memcpy(handshake + offset , paquete_hs->buffer->stream, paquete_hs->buffer->size);
    offset += sizeof(int32_t);
    
    send(socket_kernel_scheduler, handshake, tamano_paquete(paquete_hs),0);

    free(handshake);
    liberar_paquete(paquete_hs);

}*/
void  conexion_kernel_memory(){
    socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }

    t_paquete* paquete = crear_paquete(CPU_HANDSHAKE);
    paquete->buffer = crear_buffer(sizeof(int32_t));
    anadir_a_buffer(paquete->buffer, &id_cpu, sizeof(int32_t));
    enviar_paquete(paquete, socket_kernel_memory);
    liberar_paquete(paquete);

    t_paquete* paquete_ok = recibir_paquete(socket_kernel_memory);

    if(paquete_ok->codigo_operacion == OK_CPU_HANDSHAKE){
        t_confirmacion confirmacion;
        memcpy(&(confirmacion), paquete_ok->buffer>stream, sizeof(uint32_t));
        liberar_paquete(paquete_ok);
        if(confirmacion == OK){
            log_info(logger, "CPU conectada a Kernel Memory");
        } else {
            log_error(logger, "No se pudo conectar al Kernel Memory");
            exit(EXIT_FAILURE);
        }
    } 
}


void  conexion_kernel_scheduler() {
    socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    if (socket_kernel_scheduler == -1) {
        log_error(logger, "No se pudo conectar al Kernel Scheduler");
        exit(EXIT_FAILURE);
    }

    t_paquete* paquete = crear_paquete(CPU_HANDSHAKE);
    paquete->buffer = crear_buffer(sizeof(int32_t));
    anadir_a_buffer(paquete->buffer, &id_cpu, sizeof(int32_t));
    enviar_paquete(paquete, socket_kernel_scheduler);
    liberar_paquete(paquete);

    t_paquete* paquete_ok = recibir_paquete(socket_kernel_scheduler);

    if(paquete_ok->codigo_operacion == OK_CPU_HANDSHAKE){
        t_confirmacion confirmacion;
        memcpy(&(confirmacion), paquete_ok->buffer>stream, sizeof(uint32_t));
        liberar_paquete(paquete_ok);
        if(confirmacion == OK){
            log_info(logger, "CPU conectada a Kernel Scheduler");
        } else {
            log_error(logger, "No se pudo conectar al Kernel Scheduler");
            exit(EXIT_FAILURE);
        }
    } 

}
*/

void obtenerConfig(char* path) {
    config = config_create(path);
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    ip_memory_stick = config_get_string_value(config,"IP_MEMORY_STICK");
    puerto_memory_stick = config_get_string_value(config,"PUERTO_MEMORY_STICK");
    ip_kernel_scheduler = config_get_string_value(config, "IP_KERNEL_SCHEDULER");
    puerto_kernel_scheduler = config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        switch (argc)
        {
        case 2:
            fprintf(stderr, "No se indicó el número de CPU\n");
            break;
        
        case 1:
            fprintf(stderr, "No se indicó el archivo de Configuración.\n");
            break;
        }
        return EXIT_FAILURE;
    }
    id_cpu = atoi(argv[2]);
    obtenerConfig(argv[1]);

    logger = log_create("cpu.log", "CPU", true, log_level);

    // Conexion de CPU con Kernel Scheduler (servidor)
    conexion_kernel_scheduler();
    
    // Conexion de CPU con Kernel Memory (servidor)
    conexion_kernel_memory();

    // Conexion de CPU con Memory Stick (servidor)
    int socket_memory_stick = crear_conexion(ip_memory_stick, puerto_memory_stick);
    if (socket_memory_stick == -1) {
        log_error(logger, "No se pudo conectar al Memory Stick");
        exit(EXIT_FAILURE);
    }
    handshake(socket_memory_stick);

    log_info(logger, "CPU conectada a Memory Stick");
    //int socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler); //<-- ESTA REPETIDO
    //if (socket_kernel_scheduler == -1) {
    //    log_error(logger, "No se pudo conectar al Kernel Scheduler");
    //    exit(EXIT_FAILURE);
    //}
    //conexion_kernel_scheduler();
    int socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    if (socket_kernel_scheduler == -1) {
        log_error(logger, "No se pudo conectar al Kernel Scheduler");
        exit(EXIT_FAILURE);
    }
    handshake(socket_kernel_scheduler);
    log_info(logger, "CPU conectada a Kernel Scheduler");

}

void handshake(int socket) {
    t_paquete* paquete = crear_paquete(CPU_HANDSHAKE);
    paquete->buffer = crear_buffer(sizeof(int32_t));
    anadir_a_buffer(paquete->buffer, &id_cpu, sizeof(int32_t));
    enviar_paquete(paquete, socket);
    liberar_paquete(paquete);
}