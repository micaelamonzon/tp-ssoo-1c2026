#include "main.h"

// Kernel Scheduler es Cliente y Servidor a la vez
int main(int argc, char* argv[]) {
    obtenerConfig();

    logger = log_create("kernel_scheduler.log", "KERNELSCHEDULER", true, log_level);
    int socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if(socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Kernel Scheduler conectado a Kernel Memory");

    //NO IDENTIFICA QUIEN SE CONECTO
    int socket_servidor = iniciar_servidor(ip_kernel_scheduler, puerto_kernel_scheduler);

    int socket_cpu = esperar_cliente(socket_servidor); 
    //log_info(logger, "Se conecto con la CPU");
    recibirHandshake(socket_cpu,CPU);

    int socket_io = esperar_cliente(socket_servidor);
    //log_info(logger, "Se conectó IO");
    recibirHandshake(socket_io,IO);

    int operacion =
    recibir_operacion(socket_cpu);

    if(operacion == MENSAJE) {

        int size;
        char* buffer = recibir_buffer(&size, socket_cpu);
        log_info(logger, "Mensaje recibido: %s",buffer);
    }
}

void obtenerConfig() {
    config = config_create("scheduler.config");
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    ip_kernel_scheduler = config_get_string_value(config, "IP_KERNEL_SCHEDULER");
    puerto_kernel_scheduler = config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");
}
/*
int main(int argc, char* argv[]) {

    obtenerConfig();

    logger = log_create("kernel_scheduler.log","KERNELSCHEDULER",true,log_level);

    int socket_kernel_memory =
        crear_conexion(ip_kernel_memory,puerto_kernel_memory);

    if(socket_kernel_memory == -1) {
        log_error(logger,"No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }

    log_info(logger,
        "Kernel Scheduler conectado a Kernel Memory");

    int socket_servidor =
        iniciar_servidor(
            ip_kernel_scheduler,
            puerto_kernel_scheduler
        );

    while(1) {

        int socket_cliente =
            esperar_cliente(socket_servidor);

        recibirHandshake(
            socket_cliente,
            KERNEL_SCHEDULER
        );
    }

    return 0;
}*/