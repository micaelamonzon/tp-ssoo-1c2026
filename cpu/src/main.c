#include "main.h"

int main(int argc, char* argv[]) {
    obtenerConfig();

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
    //realizarHandshake(socket_memory_stick);

    // Conexion de CPU con Kernel Scheduler (servidor)
    int socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    //if (socket_kernel_scheduler == -1) {
    //    log_error(logger, "No se pudo conectar al Kernel Scheduler");
    //    exit(EXIT_FAILURE);
    //}
    log_info(logger, "CPU conectada a Kernel Scheduler");
    realizarHandshake(socket_kernel_scheduler,CPU);
    

    return 0;
}
/*
    // Prueba envio de mensaje a Scheduler
    t_paquete* paquete = crear_paquete(MENSAJE);
    char* mensaje = "Hola";
    agregar_a_paquete(paquete, mensaje, strlen(mensaje) + 1);
    enviar_paquete(paquete, socket_kernel_scheduler);

*/




void obtenerConfig() {
    config = config_create("cpu.config");
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    ip_memory_stick = config_get_string_value(config,"IP_MEMORY_STICK");
    puerto_memory_stick = config_get_string_value(config,"PUERTO_MEMORY_STICK");
    ip_kernel_scheduler = config_get_string_value(config, "IP_KERNEL_SCHEDULER");
    puerto_kernel_scheduler = config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");
}
/*
void realizarHandshake(int socket) {
    int32_t handshake_cliente = 1;
    int32_t resultado;

    send(socket, &handshake_cliente, sizeof(int32_t), 0);
    recv(socket, &resultado, sizeof(int32_t), MSG_WAITALL);

    if(resultado == 0) {
        log_info(logger, "## Conectado a Memory Stick");
    }
    else {
        log_error(logger, "No se pudo conectar al Memory Stick");
        exit(EXIT_FAILURE);
    }
}*/