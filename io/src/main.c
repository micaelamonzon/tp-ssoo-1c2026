#include <utils/cliente.h>
// Cliente
t_config* config;
t_log* logger;
t_log_level log_level;

int main(int argc, char* argv[]) {
    t_log* logger = log_create("tp.log", "IO", true, LOG_LEVEL_INFO);
    int conexion;

    log_info(logger, "Iniciando IO");

    conexion = crear_conexion(ip, puerto);
}

void obtenerConfig(){
    config = config_create("io.config");
    //puerto_escucha = config_get_string_value(config,"PUERTO_ESCUCHA");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
}