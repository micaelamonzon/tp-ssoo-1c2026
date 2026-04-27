#include "main.h"
// Servidor y cliente

int main(int argc, char* argv[]) {
    obtenerConfig();
    
    logger = log_create("memorystick.log", "MEMORY_STICK", true, log_level);

    // Empiezo conexion entre Memory stick y KERNEL MEMORY (servidor)
    int socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory"); // Si el KM no esta activo entonces el programa deja de ejecutar
        exit(EXIT_FAILURE);
    }
    //realizarHandshake(socket_kernel_memory);

    // Empiezo conexion entre CPU Y memory stick (servidor)
    int socket_servidor = iniciar_servidor(ip_memory_stick, puerto_memory_stick);
    int socket_cpu = esperar_cliente(socket_servidor);
    //recibirHandshake(socket_cpu);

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
/*
void realizarHandshake(int socket) {
    int32_t handshake_cliente = 1;
    int32_t resultado;

    send(socket, &handshake_cliente, sizeof(int32_t), 0);
    recv(socket, &resultado, sizeof(int32_t), MSG_WAITALL);

    if(resultado == 0) {
        log_info(logger, "## Conectado a Kernel Memory");
    }
    else {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }
}

void recibirHandshake(int socket) {
    int32_t handshake_recibido;
    int32_t resultOK = 0;
    int32_t resultError = -1;

    recv(socket, &handshake_recibido, sizeof(int32_t), MSG_WAITALL);

    if (handshake_recibido == 1) {
        send(socket, &resultOK, sizeof(int32_t), 0);
        log_info(logger, "## CPU <ID CPU> Conectada");
    } 
    else {
        send(socket, &resultError, sizeof(int32_t), 0);
        log_error(logger, "No se pudo conectar a la CPU");
        //necesito hacer exit_failure???
    }
}*/