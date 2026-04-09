#include <utils/utils.h>

// Kernel Scheduler es Cliente y Servidor a la vez
int main(int argc, char* argv[]) {
    int conexion;
    char* ip;
	char* puerto;
    logger1 = iniciar_logger();
    t_log* logger1 = log_create("tp.log","tp",true,LOG_LEVEL_INFO);
    log_info(logger1,"Iniciando Kernel Scheduler");
    log_destroy(logger1);

    iniciar_config();

    iniciar_servidor();

    conexion = crear_conexion(ip, puerto);
    
    return 0;
}
