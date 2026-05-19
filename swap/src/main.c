#include "main.h"

void  conexion_kernel_memory(){
    socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }

    t_paquete* paquete = crear_paquete(SWAP_HANDSHAKE);
    paquete->buffer = crear_buffer(sizeof(int8_t));
    enviar_paquete(paquete, socket_kernel_memory);
    liberar_paquete(paquete);

    t_paquete* paquete_ok = recibir_paquete(socket_kernel_memory);

    if(paquete_ok->codigo_operacion == OK_SWAP_HANDSHAKE){
        t_confirmacion confirmacion;
        memcpy(&(confirmacion), paquete_ok->buffer>stream, sizeof(uint8_t));
        liberar_paquete(paquete_ok);
        if(confirmacion == OK){
            log_info(logger, "SWAP conectado a Kernel Memory");
        } else {
            log_error(logger, "No se pudo conectar al Kernel Memory");
            exit(EXIT_FAILURE);
        }
    } 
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

}

void obtenerConfig(char* path){
    config = config_create(path);
    puerto_kernel_memory = config_get_string_value(config,"PUERTO_KERNEL_MEMORY");
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
}

/*Dado que la administración del espacio de SWAP es tarea del Kernel Memory, este módulo no deberá 
contar con ninguna estructura administrativa más allá de lo necesario para leer y/o escribir el
archivo utilizado para persistir la información.

SWAP solamente podrá responder a 2 operaciones que consisten en la escritura o lectura de los datos.
En ambos casos las operaciones siempre tendrán el tamaño de 1 bloque.*/
