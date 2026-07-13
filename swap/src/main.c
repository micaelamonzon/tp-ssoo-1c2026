#include "main.h"

// Cliente
int main(int argc, char* argv[]) {
    if (argc < 2)
    {
        fprintf(stderr, "No se indicó el archivo de Configuración.\n");
        return EXIT_FAILURE;
    }
    obtenerConfig(argv[1]);

    logger = log_create("swap.log", "SWAP", true, log_level);
    iniciar_archivo();
    conexion_kernel_memory();

    pthread_create(&hilo_kernel_memory, NULL, atender_kernel_memory,NULL);
    pthread_join(hilo_kernel_memory, NULL);

    return 0;

}

void obtenerConfig(){
    config = config_create("swap.config");
    puerto_kernel_memory = config_get_string_value(config,"PUERTO_KERNEL_MEMORY");
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
    file_path = config_get_string_value(config, "SWAP_FILE_PATH");
    file_size = config_get_int_value(config, "SWAP_FILE_SIZE");
    file_block_size = config_get_int_value(config, "BLOCK_SIZE");
}

void conexion_kernel_memory() {
    socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }
    handshake(socket_kernel_memory);
    log_info(logger, "Conectado a Kernel Memory");
}

void* atender_kernel_memory(void* args){
    while(1){
        recibir_paquete(socket_kernel_memory);
        printf("Me llegó un mensaje!");
    }
}

void handshake(int socket) {
    t_paquete* paquete = crear_paquete(SWAP_HANDSHAKE);
    paquete->buffer = crear_buffer(sizeof(uint8_t));

    uint32_t cantidad_bloques = file_size / file_block_size ;

    anadir_a_buffer(paquete->buffer, &file_block_size, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &cantidad_bloques, sizeof(uint32_t));
    enviar_paquete(paquete, socket);
}