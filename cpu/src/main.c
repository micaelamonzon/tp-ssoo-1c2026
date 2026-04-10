#include <utils/cliente.h>
t_config* config;
t_log* logger;
t_log_level log_level;
char* ip_kernel;
char* puerto_kernel;

int main(int argc, char* argv[]) {
    obtenerConfig();

    logger = log_create("cpu.log", "CPU", true, log_level);
    int socket_kernel = crear_conexion(ip_kernel,puerto_kernel); // conexion con kernel memory
    if (socket_kernel == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "cpu");
}

void obtenerConfig(){
    config = config_create("cpu.config");
    ip_kernel = config_get_string_value(config,"IP_KERNEL");
    puerto_kernel = config_get_string_value(config, "PUERTO_KERNEL");
     log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
}
