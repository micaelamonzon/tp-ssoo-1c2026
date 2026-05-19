#include "main.h"
// Servidor y cliente

void* atender_cpu_hilo(void* arg) {
    int socket_cpu = *(int*)arg;
    free(arg);
    atender_cpu(socket_cpu);
    close(socket_cpu);
    log_info(logger, "Finalizada conexión con una CPU");
    return NULL;
}

int main(int argc, char* argv[]) {
    if(argc < 3) {
        fprintf(stderr, "Uso: %s [Config] [Tamaño]\n", argv[0]);
        return EXIT_FAILURE;
    }

    tamanio_memoria = atoi(argv[2]);
    obtenerConfig(argv[1]);

    logger = log_create("memorystick.log", "MEMORY_STICK", true, log_level);

    espacio_reservado = malloc(tamanio_memoria);
    memset(espacio_reservado, 0, tamanio_memoria);
    log_info(logger, "Memoria de %d bytes reservada", tamanio_memoria);

    // Empiezo conexion entre Memory stick y KERNEL MEMORY (servidor)
    int socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if(socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory"); // Si el KM no esta activo entonces el programa deja de ejecutar
        free(espacio_reservado);
        exit(EXIT_FAILURE);
    }
    handshake_memory(socket_kernel_memory);
    log_info(logger, "## Conectado a Kernel Memory");

    // Empiezo conexion entre CPU Y memory stick (servidor)
    int socket_servidor = iniciar_servidor(ip_memory_stick, puerto_memory_stick);
    log_info(logger, "Memory Stick listo para recibir conexiones de CPU...");

    while(true) {
        int socket_cpu = esperar_cliente(socket_servidor);
        if(socket_cpu != -1) {
            int* socket_para_hilo = malloc(sizeof(int));
            *socket_para_hilo = socket_cpu;
            pthread_t hilo_cpu;

            if(pthread_create(&hilo_cpu, NULL, atender_cpu_hilo, socket_para_hilo) == 0) {
                pthread_detach(hilo_cpu);
            } 
            else {
                log_error(logger, "No se pudo crear el hilo para la CPU");
                free(socket_para_hilo);
                close(socket_cpu);
            }
        }
    }

    free(espacio_reservado);

    return 0;
}

void obtenerConfig(char* path) {
    config = config_create(path);
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
    ip_memory_stick = config_get_string_value(config,"IP_MEMORY_STICK");
    puerto_memory_stick = config_get_string_value(config,"PUERTO_MEMORY_STICK");
}

void handshake_memory(int socket_kernel_memory) {
    uint32_t tamanio_ip = strlen(ip_memory_stick) + 1;
    uint32_t tamanio_puerto = strlen(puerto_memory_stick) + 1;
 
    uint32_t buffer_size = sizeof(uint32_t) * 3 + tamanio_ip + tamanio_puerto;

    t_paquete* paquete = crear_paquete(MEMORY_STICK_HANDSHAKE);
    paquete->buffer = crear_buffer(buffer_size);

    anadir_a_buffer(paquete->buffer, &tamanio_memoria, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &tamanio_ip, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, ip_memory_stick, tamanio_ip);
    anadir_a_buffer(paquete->buffer, &tamanio_puerto, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, puerto_memory_stick, tamanio_puerto);

    enviar_paquete(paquete, socket_kernel_memory);
    liberar_paquete(paquete);
}

void atender_cpu(int socket_cpu) {
    while(true) {
        t_paquete* paquete = recibir_paquete(socket_cpu);
        if(paquete == NULL) {
            log_error(logger, "CPU desconectada");
            break;
        }
        
        switch(paquete->codigo_operacion) {
            case CPU_HANDSHAKE: {
                uint32_t id_cpu;
                leer_buffer(paquete->buffer, &id_cpu, sizeof(uint32_t));
                log_info(logger, "## CPU %d Conectada", id_cpu);
                break;
            }
            //TODO: leer y escritura

            default:
                log_error(logger, "Operación desconocida de CPU");
                break;
        }
    
        liberar_paquete(paquete);
    }
}