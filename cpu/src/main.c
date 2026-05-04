#include "main.h"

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

    obtenerConfig(argv[1]);

    logger = log_create("cpu.log", "CPU", true, log_level);
    
    // Conexion de CPU con Kernel Memory (servidor)
    int socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "CPU conectada a Kernel Memory");

    // Conexion de CPU con Memory Stick (servidor)
    int socket_memory_stick = crear_conexion(ip_memory_stick, puerto_memory_stick);
    if (socket_memory_stick == -1) {
        log_error(logger, "No se pudo conectar al Memory Stick");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "CPU conectada a Memory Stick");

    // Conexion de CPU con Kernel Scheduler (servidor)
    conexion_kernel_scheduler();

    /*
    bytes = send(socket_kernel_scheduler, &handshake, sizeof() ,0);
    t_buffer* buffer_hs = malloc(sizeof(t_buffer)):

    buffer_hs->size= sizeof(uint32_t);  // Por el numero de CPU
    buffer_hs->offset = 0;
    buffer->stream = malloc(buffer->size);

    uint32_t numero_cpu = (uint32_t)(argv[2] - '0');

    memcpy(buffer_hs->stream + buffer_hs->offset, &numero_cpu, sizeof(uint32_t));
    buffer_hs->offset += sizeof(uint32_t);

    t_paquete* handshake = malloc(sizeof(t_paquete));
    handshake->codigo_operacion = CPU_HANDSHAKE;
    handshake->buffer = buffer_hs;

    void* a_enviar= malloc(paquete->buffer->size + sizeof(uint8_t)+sizeof(uint32_t));
    int offset = 0;

    memcpy(a_enviar + offset, &(handshake->codigo_operacion),sizeof(uint8_t));
    offset += sizeof(uint8_t);
    memcpy(a_enviar + offset, &(handshake->buffer->size),sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(a_enviar + offset, &(handshake->buffer->stream),handshake->buffer->size);
    
    send(socket_kernel_scheduler, a_enviar, buffer->size + sizeof(uint8_t) + sizeof(uint32_t), 0);

    free(a_enviar);
    free(handshake->buffer->stream);
    free(handshake->buffer);
    free(handshake);

    bytes = recv(fd_conexion, &result, sizeof(int32_t), MSG_WAITALL); */
    
    log_info(logger, "CPU conectada a Kernel Scheduler");

}

void conexion_kernel_scheduler(){
    crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    if (socket_kernel_scheduler == -1) {
        log_error(logger, "No se pudo conectar al Kernel Scheduler");
        exit(EXIT_FAILURE);
    }

    send();
}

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
