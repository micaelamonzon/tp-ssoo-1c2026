#include "main.h"

// Kernel Memory es Servidor
int main(int argc, char* argv[]) {
    obtenerConfig();

    logger = log_create("kernel_memory.log", "KERNEL_MEMORY", true, log_level);

    log_info(logger, "KERNELMEMORY");
    
    int socket_servidor = iniciar_servidor(ip_kernel_memory, puerto_kernel_memory);

    //ESTO ES DE PRUEBA
    while(true) {
        int socket_cliente = esperar_cliente(socket_servidor);
        if(socket_cliente != -1) {
            identificar_cliente(socket_cliente);
        }
    }

    /*int socket_cpu = esperar_cliente(socket_servidor); 
    log_info(logger, "Se conecto con la CPU");

    int socket_memory_stick = esperar_cliente(socket_servidor); 

    int socket_kernel_scheduler = esperar_cliente(socket_servidor); 
    log_info(logger, "Se conecto con la Kernel Scheduler");
    
    int socket_swap = esperar_cliente(socket_servidor);
    log_info(logger, "Se conecto con el Swap");*/
    
    /*int cliente = esperar_cliente(kernel_mem_fd, logger);

    if(cliente != 1) {
        int cod_op = recibir_operacion(cliente);
        log_info(logger, "Operacion recibida: %d", cod_op);
    }
*/
    log_destroy(logger);

    return 0;
}

void obtenerConfig(){
    config = config_create("memory.config");
    puerto_kernel_memory = config_get_string_value(config,"PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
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
}