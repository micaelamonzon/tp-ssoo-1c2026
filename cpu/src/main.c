#include "main.h"
/*
void conexion_kernel_scheduler() {
    socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    if (socket_kernel_scheduler == -1) {
        log_error(logger, "No se pudo conectar al Kernel Scheduler");
        exit(EXIT_FAILURE);
    }

    t_paquete* paquete_hs = crear_paquete(CPU_HANDSHAKE);
    t_buffer* buffer_hs = crear_buffer(sizeof(int32_t));

    anadir_a_buffer(buffer_hs, &id_cpu, sizeof(int32_t));

    paquete_hs->buffer = buffer_hs;

    void* handshake = malloc(sizeof(int8_t)+sizeof(int32_t)+paquete_hs->buffer->size); //CodOp + Valor SizeBuffer + Size buffer
    int offset = 0;
    memcpy(handshake + offset , &(paquete_hs->codigo_operacion), sizeof(int8_t));
    offset += sizeof(int8_t);
    memcpy(handshake + offset , &(paquete_hs->buffer->size), sizeof(int32_t));
    offset += sizeof(int32_t);    
    memcpy(handshake + offset , paquete_hs->buffer->stream, paquete_hs->buffer->size);
    offset += sizeof(int32_t);
    
    send(socket_kernel_scheduler, handshake, tamano_paquete(paquete_hs),0);

    free(handshake);
    liberar_paquete(paquete_hs);
    // TODO que confirme que lo recibio --> recv(socket_kernel_scheduler, )
}
*/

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
    int socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }
    handshake(socket_kernel_memory);

    log_info(logger, "CPU conectada a Kernel Memory");

    // Conexion de CPU con Memory Stick (servidor)
    int socket_memory_stick = crear_conexion(ip_memory_stick, puerto_memory_stick);
    if (socket_memory_stick == -1) {
        log_error(logger, "No se pudo conectar al Memory Stick");
        exit(EXIT_FAILURE);
    }
    handshake(socket_memory_stick);

    log_info(logger, "CPU conectada a Memory Stick");
    //int socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler); //<-- ESTA REPETIDO
    //if (socket_kernel_scheduler == -1) {
    //    log_error(logger, "No se pudo conectar al Kernel Scheduler");
    //    exit(EXIT_FAILURE);
    //}
    //conexion_kernel_scheduler();
    int socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    if (socket_kernel_scheduler == -1) {
        log_error(logger, "No se pudo conectar al Kernel Scheduler");
        exit(EXIT_FAILURE);
    }
    handshake(socket_kernel_scheduler);
    log_info(logger, "CPU conectada a Kernel Scheduler");

    //Espera un PID del Scheduler, ejecuta el ciclo de instruccion y devuelve el contexto al terminar (syscall o interrupcion)
    while(1) {
        t_paquete* paquete = recibir_paquete(socket_kernel_scheduler);
        if(paquete == NULL) {
            log_error(logger, "Conexión con Kernel Scheduler perdida. Cerrando CPU.");
            break;
        }
        if(paquete->codigo_operacion != DESPACHAR_PROCESO) {
            log_warning(logger, "Código de operación inesperado: %d", paquete->codigo_operacion);
            liberar_paquete(paquete);
            continue;
        }
        uint32_t pid;
        leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
        liberar_paquete(paquete);
        ciclo_de_instruccion(socket_kernel_scheduler, socket_kernel_scheduler, socket_kernel_memory, pid);
    }

    log_destroy(logger);
    config_destroy(config);
    return EXIT_SUCCESS;
}
 
void handshake(int socket) {
    t_paquete* paquete = crear_paquete(CPU_HANDSHAKE);
    paquete->buffer = crear_buffer(sizeof(int32_t));
    anadir_a_buffer(paquete->buffer, &id_cpu, sizeof(int32_t));
    enviar_paquete(paquete, socket);
    liberar_paquete(paquete);
}