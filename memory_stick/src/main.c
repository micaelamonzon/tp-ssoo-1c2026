#include "main.h"
// Servidor y cliente


int main(int argc, char* argv[]) {
    obtenerConfig();
    
    logger = log_create("memorystick.log", "MEMORY_STICK", true, log_level);

    // Empiezo conexion entre Memory stick y KERNEL MEMORY (servidor)
    int socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        //si el KM no esta activo entonces el programa deja de ejecutar
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Memory Stick conectada al Kernel Memory");

    // Empiezo conexion entre CPU Y memory stick (servidor)
    int socket_servidor = iniciar_servidor(ip_memory_stick, puerto_memory_stick);
    int socket_memory_stick = esperar_cliente(socket_servidor);
    return 0;
}

void obtenerConfig() {
    config = config_create("stick.config");
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
    ip_memory_stick = config_get_string_value(config,"IP_MEMORY_STICK");
    puerto_memory_stick = config_get_string_value(config,"PUERTO_MEMORY_STICK");
}
