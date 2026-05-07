#include "main.h"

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
    id_cpu = (int32_t) atoi(argv[2]);
    obtenerConfig(argv[1]);

    logger = log_create("cpu.log", "CPU", true, log_level);
    
    // Conexion de CPU con Kernel Memory (servidor)
    int socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }
    handshake(socket_kernel_memory);

    log_info(logger, "CPU conectada a Kernel Memory");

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