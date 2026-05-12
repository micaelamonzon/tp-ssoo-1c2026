#include "main.h"

t_log* logger;
// Kernel Memory es Servidor
int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        fprintf(stderr, "No se indicó el archivo de Configuración.\n");
        return EXIT_FAILURE;
    }
    
    obtenerConfig(argv[1]);

    logger = log_create("kernel_memory.log", "KERNEL_MEMORY", 1, log_level);

    // Inicio Servidor
    socket_kernel_memory = iniciar_servidor(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1){
        fprintf(stderr, "Hubo un error al iniciar el servidor.\n");
        return EXIT_FAILURE;
    }
    log_info(logger, "Se inició el servidor");

    lista_data_memory_sticks = list_create();
    lista_data_cpus = list_create();
    total_memoria =0;

    // Thread que se encarga de las conexiones
    pthread_create(&hilo_clientes, NULL, identificar_clientes, NULL);
    pthread_join(hilo_clientes,NULL);

    if(cliente != 1) {
        int cod_op = recibir_operacion(cliente);
        log_info(logger, "Operacion recibida: %d", cod_op);
    }
*/
    log_destroy(logger);

    return 0;
}

void obtenerConfig(char *path)
{
    config = config_create(path);
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    ip_kernel_memory = config_get_string_value(config, "IP_KERNEL_MEMORY");
}

//ESTO ES DE PRUEBA
void identificar_cliente(int socket_cliente) {
    t_paquete* paquete = recibir_paquete(socket_cliente);
    switch(paquete->codigo_operacion) {
        case MEMORY_STICK_HANDSHAKE: {
            int32_t tam_memoria;
            leer_buffer(paquete->buffer, &tam_memoria, sizeof(int32_t));
            log_info(logger,"## Memory Stick conectada con %d bytes", tam_memoria);

            break;
        }

        case CPU_HANDSHAKE: {
            int32_t id_cpu;
            leer_buffer(paquete->buffer, &id_cpu, sizeof(int32_t));
            log_info(logger, "## CPU %d Conectada", id_cpu);

            break;
        }

        default:
            log_warning(logger, "Modulo desconocido");
            break;
    }

    liberar_paquete(paquete);
}

void enviar_contexto_cpu(t_pcb *contexto, int socket_cpu){
    t_paquete* paquete = crear_paquete(EXEC_PROCESS);
    crear_paquete_contexto(paquete, contexto);
    enviar_paquete(paquete, socket_cpu);
    liberar_paquete(paquete);
<<<<<<< HEAD
}
=======
}
>>>>>>> b9e9042 (utils-contexto-kernelmemory-enviarinst)
