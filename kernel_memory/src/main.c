#include "main.h"
t_config* config;
t_log* logger;
t_log_level log_level;
char* puerto_kernel_memory;
char* ip_kernel_memory;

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
    log_info(logger, "Se conecto con el Memory Stick");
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
