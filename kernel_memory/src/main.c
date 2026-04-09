#include <utils/utils.h>

// Kernel Memory es Servidor
int main(int argc, char* argv[]) {
    t_log* logger = log_create("tp.log", "KERNEL_MEMORY", true, LOG_LEVEL_INFO);

    iniciar_config();
    
    int kernel_mem_fd = iniciar_servidor(logger);
    
    log_info(logger, "Iniciando Kernel Memory");

    /*int cliente = esperar_cliente(kernel_mem_fd, logger);

    if(cliente != 1) {
        int cod_op = recibir_operacion(cliente);
        log_info(logger, "Operacion recibida: %d", cod_op);
    }

    log_destroy(logger);*/

    return 0;
}
