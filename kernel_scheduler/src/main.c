#include <utils/cliente.h>
#include <utils/server.h>

// Kernel Scheduler es Cliente y Servidor a la vez
int main(int argc, char* argv[]) {
    int conexion;
    char* ip;
	char* puerto;
    logger1 = iniciar_logger();
    t_log* logger1 = log_create("kernel_scheduler.log","tp",true,LOG_LEVEL_INFO);
    log_info(logger1,"Iniciando Kernel Scheduler");
    

    iniciar_config();

    int socket_servidor = iniciar_servidor(logger1);

    conexion = crear_conexion(ip, puerto);

    log_destroy(logger1);
    
    return 0;
}
