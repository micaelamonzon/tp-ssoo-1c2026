#include "main.h"
// Servidor y cliente

static int socket_servidor_global = -1;

static void finalizar_memory_stick(int senial) {
    (void)senial;
    log_info(logger, "Señal de finalización recibida, cerrando Memory Stick...");

    if(socket_servidor_global != -1) {
        close(socket_servidor_global);
    }
    if(socket_kernel_memory != -1) {
        close(socket_kernel_memory);
    }

    liberar_memoria();
    log_destroy(logger);
    exit(EXIT_SUCCESS);
}

int main(int argc, char* argv[]) {
    if(argc < 3) {
        fprintf(stderr, "Uso: %s [Config] [Tamaño]\n", argv[0]);
        return EXIT_FAILURE;
    }

    obtenerConfig(argv[1]);

    logger = log_create("memorystick.log", "MEMORY_STICK", true, log_level);

    tamanio_memoria = atoi(argv[2]);
    if(tamanio_memoria <= 0) {
        log_error(logger, "El tamaño de memoria debe ser un entero positivo");
        return EXIT_FAILURE;
    }

    inicializar_memoria();
    log_info(logger, "Memoria de %d bytes reservada", tamanio_memoria);

    signal(SIGINT, finalizar_memory_stick);
    signal(SIGTERM, finalizar_memory_stick);

    int socket_servidor = iniciar_servidor(ip_memory_stick, puerto_memory_stick);
    socket_servidor_global = socket_servidor;

    socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if(socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        close(socket_servidor);
        liberar_memoria();
        exit(EXIT_FAILURE);
    }

    handshake_memory(socket_kernel_memory);
    log_info(logger, "Conectado a Kernel Memory");

    pthread_t hilo_km;
    pthread_create(&hilo_km, NULL, atender_kernel_memory, &socket_kernel_memory);
    pthread_detach(hilo_km);

    log_info(logger, "Memory Stick listo para recibir conexiones de CPU...");

    while(true) {
        int socket_cpu = esperar_cliente(socket_servidor); //No es global porque en realidad son dif cpus
        if(socket_cpu != -1) {
            int* socket_para_hilo = malloc(sizeof(int));
            if(socket_para_hilo == NULL) {
                log_error(logger, "No se pudo reservar memoria para atender la CPU");
                close(socket_cpu);
                continue;
            }
            *socket_para_hilo = socket_cpu;
            pthread_t hilo_cpu;

            if(pthread_create(&hilo_cpu, NULL, atender_cpu, socket_para_hilo) == 0) {
                pthread_detach(hilo_cpu);
            } else {
                log_error(logger, "No se pudo crear el hilo para la CPU");
                free(socket_para_hilo);
                close(socket_cpu);
            }
        }
    }

    close(socket_servidor);
    liberar_memoria();
    return 0;
}

void obtenerConfig(char* path) {
    config = config_create(path);
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
    ip_memory_stick = config_get_string_value(config,"IP_MEMORY_STICK");
    puerto_memory_stick = config_get_string_value(config,"PUERTO_MEMORY_STICK");
    memory_delay = config_get_int_value(config, "MEMORY_DELAY");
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
}