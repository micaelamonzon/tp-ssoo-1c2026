#include <utils/server.h>
#include <utils/cliente.h>
// Servidor y cliente
t_config* config;
t_log* logger;
t_log_level log_level;
char* ip_kernel_memory;
char* puerto_kernel_memory;

int main(int argc, char* argv[]) {
    obtenerConfig();
    
    logger = log_create("memorystick.log", "MEMORY_STICK", true, log_level);
    int socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Memory Stick conectada al Kernel Memory");
}

void obtenerConfig() {
    config = config_create("stick.config");
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
}
