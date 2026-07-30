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
    pthread_mutex_init(&mutex_lista_memory_sticks, NULL);
    lista_data_cpus = list_create();
    pthread_mutex_init(&mutex_lista_cpus, NULL);
    inicializar_memoria();
    inicializar_mapa_segmentos();
    sem_init(&finalizar,0,0);
    pthread_mutex_init(&mutex_contador_clientes,NULL);
    pthread_mutex_init(&mutex_finalizar_proceso, NULL);

    // Thread que se encarga de las conexiones
    pthread_create(&hilo_clientes, NULL, identificar_clientes, NULL);
    pthread_join(hilo_clientes,NULL);
    
    pthread_mutex_destroy(&mutex_contador_clientes);
    pthread_mutex_destroy(&mutex_finalizar_proceso);
    log_destroy(logger);
    config_destroy(config);
    sem_destroy(&finalizar);
    liberar_estructuras_swap();
    list_destroy(lista_data_memory_sticks);

    return 0;
}

void obtenerConfig(char *path){
    config = config_create(path);

    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    ip_kernel_memory = config_get_string_value(config, "IP_KERNEL_MEMORY");
    puerto_kernel_memory =config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    segment_max_size = config_get_int_value(config, "SEGMENT_MAX_SIZE");
    allocation_strategy = config_get_string_value(config, "ALLOCATION_STRATEGY");
    instruction_delay= config_get_int_value(config, "INSTRUCTION_DELAY");
    compaction_delay= config_get_int_value(config, "COMPACTION_DELAY");
    script_basepath = config_get_string_value(config, "SCRIPTS_BASEPATH");
}