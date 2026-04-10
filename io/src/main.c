#include <utils/cliente.h>
// Cliente
int main(int argc, char* argv[]) {
    t_log* logger = log_create("tp.log", "IO", true, LOG_LEVEL_INFO);
    int conexion;

    log_info(logger, "Iniciando IO");

    conexion = crear_conexion(ip, puerto);
}
