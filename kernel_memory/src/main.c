#include <utils/utils.h>

// Kernel Memory es Servidor
int main(int argc, char* argv[]) {

    t_log_level log_level_info;
    t_log* logger = log_create("kernel_memory.log", "KERNEL_MEMORY", true, log_level_info);

    iniciar_config();
    
    int socket_servidor= iniciar_servidor(logger);
    int socket_cliente= esperar_cliente(/*socket_servidor*/,logger);
    log_info(logger, "Iniciando Kernel Memory");

    /*int cliente = esperar_cliente(kernel_mem_fd, logger);

    if(cliente != 1) {
        int cod_op = recibir_operacion(cliente);
        log_info(logger, "Operacion recibida: %d", cod_op);
    }

    log_destroy(logger);*/

    return 0;
}

void obtenerConfiguracion(){
}
