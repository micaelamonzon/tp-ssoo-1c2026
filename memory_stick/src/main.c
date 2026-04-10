#include <utils/server.h>
#include <utils/cliente.h>
// Servidor y cliente
int main(int argc, char* argv[]) {
    t_log* logger = log_create("tp.log", "MEMORY_STICK", true, LOG_LEVEL_INFO);

    int conexion;

    iniciar_config();

    log_info(logger, "Iniciando Memory Stick");

    int socket_servidor = iniciar_servidor(logger);

    conexion = crear_conexion(ip, puerto);
}
