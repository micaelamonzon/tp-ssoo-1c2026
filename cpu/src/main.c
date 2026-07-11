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

    //Inicializacion de contexto
    contexto_recibido.tabla_segmentos = NULL;
    contexto_recibido.seg_fault = false;

    //Inialización de semaforo e mutex
    sem_init(&sem_cpu_libre, 0, 1);
    sem_init(&sem_fetch, 0, 0);
    sem_init(&sem_contexto, 0, 0);
    sem_init(&sem_tam_max, 0, 0);
    sem_init(&sem_contexto_actualizado, 0, 0);
    pthread_mutex_init(&mutex_interrupcion, NULL);
    pthread_mutex_init(&mutex_lista_memory_sticks, NULL);
    pthread_mutex_init(&mutex_instruccion, NULL);
    pthread_mutex_init(&mutex_contexto, NULL);

    // Thread que se encarga de K.M
    pthread_create(&hilo_kernel_memory, NULL, atender_kernel_memory, NULL);

    /*Se espera a que el Kernel Memory nos haya mandado el ENVIO_TAM_MAX antes de habilitar
    la conexión con el Kernel Scheduler. Si no se esperara, el Kernel Scheduler podría
    despacharnos un proceso (DESPACHAR_PROCESO) antes de que tam_max_segmento tenga un valor
    válido, y mmu_traducir() haría una división por cero (tam_max_segmento arranca en 0).*/
    sem_wait(&sem_tam_max);

    // Conexion de CPU con Kernel Scheduler (servidor)
    conexion_kernel_scheduler();
    // Thread que se encarga de la K.S
    pthread_create(&hilo_kernel_scheduler, NULL, atender_kernel_scheduler, NULL);
   //Espera un PID del Scheduler, ejecuta el ciclo de instruccion y devuelve el contexto al terminar (syscall o interrupcion)

 
    pthread_join(hilo_kernel_memory,NULL);
    pthread_join(hilo_kernel_scheduler,NULL);
    
    //TODO LIMPIAR TODO CUANDO FINALIZA
    sem_destroy(&sem_cpu_libre);
    sem_destroy(&sem_fetch);
    sem_destroy(&sem_contexto);
    sem_destroy(&sem_tam_max);
    sem_destroy(&sem_contexto_actualizado);
    pthread_mutex_destroy(&mutex_interrupcion);
    pthread_mutex_destroy(&mutex_lista_memory_sticks);
    pthread_mutex_destroy(&mutex_instruccion);
    pthread_mutex_destroy(&mutex_contexto);
    log_destroy(logger);
    config_destroy(config);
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