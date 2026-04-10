#include "main.h"
t_config* config;
t_log* logger;
t_log_level log_level;
int puerto_escucha;

// Kernel Memory es Servidor
int main(int argc, char* argv[]) {

    obtenerConfig();

    logger = log_create("kernel_memory.log", "KERNEL_MEMORY", true, log_level);

    log_info(logger, "KERNELMEMORY");
    
    int socket_servidor = iniciar_servidor(puerto_escucha);
    int socket_cpu = esperar_cliente(socket_servidor,logger); // conexion con CPU
    //log_info(logger, "Iniciando Kernel Memory");
    log_info(logger, "Se conecto con la CPU");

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
    puerto_escucha = config_get_int_value(config,"PUERTO_ESCUCHA");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
}
