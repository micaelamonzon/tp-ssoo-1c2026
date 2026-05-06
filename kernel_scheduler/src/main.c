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

    //NO IDENTIFICA QUIEN SE CONECTO
    socket_servidor_ks = iniciar_servidor(ip_kernel_scheduler, puerto_kernel_scheduler);
    
    conexion_cpu();
    
    log_info(logger, "Se conecto con la CPU ");

    int socket_io = esperar_cliente(socket_servidor_ks);
    log_info(logger, "Se conectó IO");
    int socket_servidor = iniciar_servidor(ip_kernel_scheduler, puerto_kernel_scheduler);
    pthread_t hilo_cliente;

    while(1) {

        int* socket_cliente = malloc(sizeof(int));
        *socket_cliente = esperar_cliente(socket_servidor);
        pthread_create(&hilo_cliente, NULL, atender_cliente, socket_cliente);
        pthread_detach(hilo_cliente);
    }

    
}

void conexion_cpu(){
    socket_cpu = esperar_cliente(socket_servidor_ks); 
    t_paquete* paquete_cpu_hs = malloc(sizeof(t_paquete));
    t_buffer * buffer_cpu_hs = malloc(sizeof(t_buffer));
    paquete_cpu_hs->buffer= buffer_cpu_hs;

    recv(socket_cpu, &(paquete_cpu_hs->codigo_operacion), sizeof(uint8_t), 0);
    if(paquete_cpu_hs->codigo_operacion == CPU_HANDSHAKE){
        recv(socket_cpu, &(buffer_cpu_hs->size), sizeof(uint32_t), 0);
        printf("%d\n",buffer_cpu_hs->size);
        buffer_cpu_hs->stream = malloc(buffer_cpu_hs->size);
        recv(socket_cpu, buffer_cpu_hs->stream, buffer_cpu_hs->size, 0);

        int32_t id_cpu;
        memcpy(&(id_cpu), buffer_cpu_hs->stream, sizeof(uint32_t));
        printf("%d\n", id_cpu);

        log_info(logger, "CPU %d Conectada",id_cpu);

        

    }    
    
    

    
    

    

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
