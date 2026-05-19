#include "main.h"

// Kernel Memory es Servidor
int main(int argc, char *argv[])
{
    if (argc < 2)
    {

        fprintf(stderr, "No se indicó el archivo de Configuración.\n");
        return EXIT_FAILURE;
    }
    obtenerConfig(argv[1]);

    logger = log_create("kernel_memory.log", "KERNEL_MEMORY", true, log_level);

    // Inicio Servidor

    int socket_kernel_memory = iniciar_servidor(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1)
    {
        fprintf(stderr, "Hubo un error al iniciar el servidor.\n");
        return EXIT_FAILURE;
    }
    log_info(logger, "Se inició el servidor");

    lista_memory_sticks = list_create();
    lista_cpus = list_create();
    // Thread que se encarga de las conexiones
    pthread_t hilo_clientes;

    pthread_create(hilo_clientes, NULL, identificar_clientes, NULL);
    pthread_join(hilo_clientes,NULL);


    // TODO: liberar todo
    log_destroy(logger);

    return 0;
}

void obtenerConfig(char *path)
{
    config = config_create(path);
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    ip_kernel_memory = config_get_string_value(config, "IP_KERNEL_MEMORY");
}

void enviar_resultado(t_codigo_operacion codigo, t_confirmacion resultado, int socket){
    enviar_resultado(codigo, resultado);
    paquete_ok = crear_paquete(codigo);
    paquete_ok->buffer = crear_buffer(sizeof(int8_t));

    anadir_a_buffer(paquete_ok->buffer, &resultado, sizeof(int8_t));
    enviar_paquete(paquete_ok, socket);
    liberar_paquete(paquete_ok);
}

void identificar_clientes(void *args)
{
    while (true)
    {

        int socket_cliente = esperar_cliente(socket_kernel_memory);
        if (socket_cliente == -1)
        {
            fprintf(stderr, "Hubo un error al tratar de conectar con un cliente.\n");
            return EXIT_FAILURE;
        }

        t_paquete *paquete = recibir_paquete(socket_cliente);
        t_confirmacion resultado;

        switch (paquete->codigo_operacion)
        {
        case KERNEL_SCHEDULER_HANDSHAKE:
            socket_kernel_scheduler = socket_cliente;
            log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d", socket_kernel_scheduler);
            resultado = OK;
            enviar_resultado(OK_KERNEL_SCHEDULER_HANDSHAKE, resultado, socket_cliente);

            break;
        case SWAP_HANDSHAKE:
            socket_swap = socket_cliente;
            log_info(logger, "SWAP Conectado - FD del socket: %d",socket_swap);
            
            //pthread_create(X, NULL, atender_memory_stick(socket_cliente), NULL);
            resultado = OK;
            enviar_resultado(OK_SWAP_HANDSHAKE, resultado, socket_cliente);
            break;
        case MEMORY_STICK_HANDSHAKE:
            int32_t tam_memoria;           
            
            // Leer tamaño de memoria TODO
            leer_buffer();

            log_info(logger, "## Memory Stick conectada con %d bytes", tam_memoria);
            
            resultado = OK;
            enviar_resultado(OK_MEMORY_STICK_HANDSHAKE, resultado, socket_cliente);
            // Agrega socket de memory stick a la lista
            list_add(lista_memory_sticks, socket_cliente);

            //pthread_create(X, NULL, atender_memory_stick(socket_cliente), NULL);


            break;
        case CPU_HANDSHAKE:
            int32_t id_cpu;
            leer_buffer(paquete->buffer, &id_cpu, sizeof(int32_t));
            // Agrega socket de CPU a la lista
            list_add(lista_cpus, socket_cliente);
            
            log_info(logger, "## CPU %d Conectada", id_cpu);
            t_data_cpu* nueva_cpu = malloc(sizeof(t_data_cpu));
            nueva_cpu->socket = socket_cliente;
            nueva_cpu->id = id_cpu;

            //TODO: ver donde creo el hilo
            //pthread_create(X, NULL, atender_cpu, nueva_cpu);
            resultado = OK;
            enviar_resultado(OK_CPU_HANDSHAKE, resultado, socket_cliente);
            
            free(nueva_cpu);
            break;

        default:
            break;
        }

        liberar_paquete(paquete);
    }
}