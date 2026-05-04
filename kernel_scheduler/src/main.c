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

    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer));

    recv(socket_cpu, &(paquete->codigo_operacion), sizeof(uint8_t), 0);

    printf("%d", paquete->codigo_operacion);
    recv(socket_cpu, &(paquete->buffer->size), sizeof(uint32_t), 0);

    paquete->buffer->stream = malloc(paquete->buffer->size);
    
    recv(socket_cpu, paquete->buffer->stream, paquete->buffer->size, 0);

    uint32_t numero_cpu;
    memcpy(&(numero_cpu), paquete->buffer->stream, sizeof(uint32_t));
    printf("%d", numero_cpu);

    log_info(logger, "Se conecto con la CPU ");

    int socket_io = esperar_cliente(socket_servidor);
    log_info(logger, "Se conectó IO");
}

void obtenerConfig() {
    config = config_create("scheduler.config");
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    ip_kernel_scheduler = config_get_string_value(config, "IP_KERNEL_SCHEDULER");
    puerto_kernel_scheduler = config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");
}
