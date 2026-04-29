#include "main.h"

// Kernel Scheduler es Cliente y Servidor a la vez
int main(int argc, char* argv[]) {
    obtenerConfig();
    
    logger = log_create("kernel_scheduler.log", "KERNELSCHEDULER", true, log_level); 
    int socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if(socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Kernel Scheduler conectado a Kernel Memory");
    /*
    realizarHandshake(
        socket_kernel_memory,
        KERNEL_SCHEDULER
    ); */

    int socket_servidor = iniciar_servidor(ip_kernel_scheduler, puerto_kernel_scheduler);
    pthread_t hilo_cliente;

    while(1) {

        int* socket_cliente = malloc(sizeof(int));
        *socket_cliente = esperar_cliente(socket_servidor);
        pthread_create(&hilo_cliente, NULL, atender_cliente, socket_cliente);
        pthread_detach(hilo_cliente);
    }

    // Prueba serializacion
    t_paquete* paquete = crear_paquete(PROCESO_NUEVO);
    int pid = 42;
    agregar_a_paquete(paquete, &pid,sizeof(int));

    enviar_paquete(paquete,socket_cpu);
    return 0;
}

void obtenerConfig() {
    config = config_create("scheduler.config");
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    ip_kernel_scheduler = config_get_string_value(config, "IP_KERNEL_SCHEDULER");
    puerto_kernel_scheduler = config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");
}

/*
void* atender_cliente(void* arg) {

    int socket_cliente = *(int*) arg;
    free(arg);
    t_modulo modulo = recibirHandshake(socket_cliente);

    switch(modulo) {
        case CPU:
            log_info(logger,"Se conectó CPU");
            // atender CPU
            break;
        case IO:
            log_info(logger, "Se conectó IO");
            // atender IO
            break;
        default:
            log_error(logger, "Modulo desconocido");

            close(socket_cliente);
            break;
    }
    close(socket_cliente);
    return NULL;
}
*/
/*
int main(int argc, char* argv[]) {

    obtenerConfig();

    logger = log_create("kernel_scheduler.log","KERNELSCHEDULER",true,log_level);

    int socket_kernel_memory =
        crear_conexion(ip_kernel_memory,puerto_kernel_memory);

    if(socket_kernel_memory == -1) {
        log_error(logger,"No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }

    log_info(logger,
        "Kernel Scheduler conectado a Kernel Memory");

    int socket_servidor =
        iniciar_servidor(
            ip_kernel_scheduler,
            puerto_kernel_scheduler
        );

    while(1) {

        int socket_cliente =
            esperar_cliente(socket_servidor);

        recibirHandshake(
            socket_cliente,
            KERNEL_SCHEDULER
        );
    }

    return 0;
}*/