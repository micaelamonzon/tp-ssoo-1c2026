#include "main.h"
// Cliente

int main(int argc, char* argv[]) {
    obtenerConfig();
    
    logger = log_create("io.log", "IO", true, log_level);

    log_info(logger, "Iniciando IO");

    int socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    if(socket_kernel_scheduler == -1) {
        log_error(logger, "No se pudo conectar al Kernel Sheduler");
        exit(EXIT_FAILURE);
    }
    //log_info(logger, "IO conectado a Kernel Scheduler");
    realizarHandshake(socket_kernel_scheduler,KERNEL_SCHEDULER);

}

void obtenerConfig() {
    config = config_create("io.config");
    ip_kernel_scheduler = config_get_string_value(config,"IP_KERNEL_SCHEDULER");
    puerto_kernel_scheduler = config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
}