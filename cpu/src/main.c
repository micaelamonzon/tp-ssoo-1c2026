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

    logger = log_create("cpu.log", "CPU", true, log_level);

    // Conexion de CPU con Kernel Memory (servidor)
    conexion_kernel_memory();
    
    //Inicialización de Lista de Memory Sticks
    lista_data_memory_sticks= list_create();
    // Thread que se encarga de K.M
    pthread_create(&hilo_kernel_memory, NULL, atender_kernel_memory, NULL);
    

    // Conexion de CPU con Kernel Scheduler (servidor)
    //conexion_kernel_scheduler();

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

