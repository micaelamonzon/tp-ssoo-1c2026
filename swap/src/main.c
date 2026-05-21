#include "main.h"

// Cliente
int main(int argc, char* argv[]) {
    obtenerConfig();

    t_log* logger = log_create("swap.log", "SWAP", true, log_level);
    int socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }
    handshake(socket_kernel_memory);
    log_info(logger, "Conectado al Modulo Kernel Memory");

}
void handshake(int socket) {
    t_paquete* paquete = crear_paquete(SWAP_HANDSHAKE);
    paquete->buffer = crear_buffer(sizeof(uint8_t));
    uint8_t ok = OK;
    anadir_a_buffer(paquete->buffer, &ok, sizeof(uint8_t));
    enviar_paquete(paquete, socket);
    liberar_paquete(paquete);
}

// Cliente
int main(int argc, char* argv[]) {
    if (argc < 2)
    {
        fprintf(stderr, "No se indicó el archivo de Configuración.\n");
        return EXIT_FAILURE;
    }
    obtenerConfig(argv[1]);

    logger = log_create("swap.log", "SWAP", true, log_level);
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
}

void* atender_kernel_memory(void* args){
    while(1){
        recibir_paquete(socket_kernel_memory);
        printf("Me llegó");
    }
}

/*Dado que la administración del espacio de SWAP es tarea del Kernel Memory, este módulo no deberá 
contar con ninguna estructura administrativa más allá de lo necesario para leer y/o escribir el
archivo utilizado para persistir la información.

SWAP solamente podrá responder a 2 operaciones que consisten en la escritura o lectura de los datos.
En ambos casos las operaciones siempre tendrán el tamaño de 1 bloque.*/
