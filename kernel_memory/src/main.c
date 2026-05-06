#include "main.h"

// Kernel Memory es Servidor
int main(int argc, char* argv[]) {
    obtenerConfig();

    logger = log_create("kernel_memory.log", "KERNEL_MEMORY", true, log_level);

    log_info(logger, "KERNELMEMORY");
    
    //NO RECONOCE QUIEN SE CONECTA
    int socket_servidor = iniciar_servidor(ip_kernel_memory, puerto_kernel_memory);
    int socket_cpu = esperar_cliente(socket_servidor); 
    log_info(logger, "Se conecto con la CPU");

    int socket_memory_stick = esperar_cliente(socket_servidor); 
    //recibirHandshake(socket_memory_stick);

    int socket_kernel_scheduler = esperar_cliente(socket_servidor); 
    log_info(logger, "Se conecto con la Kernel Scheduler");
    
    int socket_swap = esperar_cliente(socket_servidor);
    log_info(logger, "Se conecto con el Swap");
    
    /*int cliente = esperar_cliente(kernel_mem_fd, logger);

    if(cliente != 1) {
        int cod_op = recibir_operacion(cliente);
        log_info(logger, "Operacion recibida: %d", cod_op);
    }

    log_destroy(logger);*/

    return 0;
}

void obtenerConfig(){
    config = config_create("memory.config");
    puerto_kernel_memory = config_get_string_value(config,"PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
    ip_kernel_memory = config_get_string_value(config, "IP_KERNEL_MEMORY");
}
/*
void recibirHandshake(int socket) {
    int32_t handshake_recibido;
    int32_t resultOK = 0;
    int32_t resultError = -1;

    recv(socket, &handshake_recibido, sizeof(int32_t), MSG_WAITALL);

    if (handshake_recibido == 1) {
        send(socket, &resultOK, sizeof(int32_t), 0);
        log_info(logger, "## Memory Stick de <TAMAÑO> bytes Conectada");
    } 
    else {
        send(socket, &resultError, sizeof(int32_t), 0);
        log_error(logger, "No se pudo conectar al Memory Stick");
        //necesito hacer exit_failure???
    }
}*/