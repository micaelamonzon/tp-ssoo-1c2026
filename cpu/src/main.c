#include "main.h"

t_log* logger;
uint32_t id_cpu;


int main(int argc, char* argv[]) {
    if (argc < 3) {
        switch (argc)
        {
        case 2:
            fprintf(stderr, "No se indicó el número de CPU\n");
            break;
        
        case 1:
            fprintf(stderr, "No se indicó el archivo de Configuración.\n");
            break;
        }
        return EXIT_FAILURE;
    }
    id_cpu = atoi(argv[2]);
    obtenerConfig(argv[1]);

    //Crea logger segun id
    char log_name[64];
    sprintf(log_name, "cpu_%d.log", id_cpu);
    logger = log_create(log_name, "CPU", true, log_level);

    // Conexion de CPU con Kernel Memory (servidor)
    conexion_kernel_memory();
    
    //Inicialización de Lista de Memory Sticks
    lista_data_memory_sticks= list_create();
    // Thread que se encarga de K.M
    pthread_create(&hilo_kernel_memory, NULL, atender_kernel_memory, NULL);
    
    // Conexion de CPU con Kernel Scheduler (servidor)
    conexion_kernel_scheduler();

  /*  //Espera un PID del Scheduler, ejecuta el ciclo de instruccion y devuelve el contexto al terminar (syscall o interrupcion)
    while(1) {
        t_paquete* paquete = recibir_paquete(socket_kernel_scheduler);
        if(paquete == NULL) {
            log_error(logger, "Conexión con Kernel Scheduler perdida. Cerrando CPU.");
            break;
        }
        if(paquete->codigo_operacion != DESPACHAR_PROCESO) {
            log_error(logger, "Código de operación inesperado: %d", paquete->codigo_operacion);
            liberar_paquete(paquete);
            continue;
        }
        uint32_t pid;
        leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
        liberar_paquete(paquete);
        ciclo_de_instruccion(socket_kernel_scheduler, socket_kernel_memory, pid);
    }

    log_destroy(logger);
    config_destroy(config);
    return EXIT_SUCCESS;
}*/
 
    pthread_join(hilo_kernel_memory,NULL);

}

void obtenerConfig(char* path) {
    config = config_create(path);
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    ip_memory_stick = config_get_string_value(config,"IP_MEMORY_STICK");
    puerto_memory_stick = config_get_string_value(config,"PUERTO_MEMORY_STICK");
    ip_kernel_scheduler = config_get_string_value(config, "IP_KERNEL_SCHEDULER");
    puerto_kernel_scheduler = config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");
}

