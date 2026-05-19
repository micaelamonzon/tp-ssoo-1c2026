#include "main.h"
// Servidor y cliente

int main(int argc, char* argv[]) {
    if(argc < 3) {
        fprintf(stderr, "Uso: %s [Config] [Tamaño]\n", argv[0]);
        return EXIT_FAILURE;
    }

    tamano_memoria = atoi(argv[2]);
    obtenerConfig(argv[1]);
    
    logger = log_create("memorystick.log", "MEMORY_STICK", true, log_level);

    espacio_reservado = malloc(tamano_memoria);
    memset(espacio_reservado, 0, tamano_memoria);
    log_info(logger, "Memoria de %u bytes reservada", tamano_memoria);

    // Empiezo conexion entre Memory stick y KERNEL MEMORY (servidor)
    int socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1) {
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
            atender_cpu(socket_cpu);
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
    t_paquete* paquete = crear_paquete(MEMORY_STICK_HANDSHAKE);
    paquete->buffer = crear_buffer(sizeof(int32_t));
    anadir_a_buffer(paquete->buffer, &tamano_memoria, sizeof(int32_t));
    enviar_paquete(paquete, socket_kernel_memory);
    liberar_paquete(paquete);
}

void atender_cpu(int socket_cpu) {
    t_paquete* paquete = recibir_paquete(socket_cpu);
    switch (paquete -> codigo_operacion)
    {
        case CPU_HANDSHAKE: {
            int32_t id_cpu;
            leer_buffer(paquete->buffer, &id_cpu, sizeof(int32_t));
            log_info(logger, "## CPU %d Conectada", id_cpu);
            liberar_paquete(paquete);
            break;
        }
    }
}