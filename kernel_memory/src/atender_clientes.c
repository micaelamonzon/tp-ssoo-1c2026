#include "atender_clientes.h"

void enviar_resultado(t_codigo_operacion codigo, t_confirmacion resultado, int socket){
    
    t_paquete* paquete_ok = crear_paquete(codigo);
    paquete_ok->buffer = crear_buffer(sizeof(int8_t));

    anadir_a_buffer(paquete_ok->buffer, &resultado, sizeof(int8_t));
    enviar_paquete(paquete_ok, socket);
    liberar_paquete(paquete_ok);
}

void* identificar_clientes(void *args)
{
    while (true)
    {
        listen(socket_kernel_memory, SOMAXCONN);
        int socket_cliente = esperar_cliente(socket_kernel_memory);
        if (socket_cliente == -1)
        {
            fprintf(stderr, "Hubo un error al tratar de conectar con un cliente.\n");
            exit(EXIT_FAILURE);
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
            leer_buffer(paquete->buffer, &tam_memoria, sizeof(int32_t));

            log_info(logger, "## Memory Stick conectada con %d bytes", tam_memoria);
            
            resultado = OK;
            enviar_resultado(OK_MEMORY_STICK_HANDSHAKE, resultado, socket_cliente);
            // Agrega socket de memory stick a la lista
            list_add(lista_memory_sticks, &socket_cliente);

            //pthread_create(X, NULL, atender_memory_stick(socket_cliente), NULL);


            break;
        case CPU_HANDSHAKE:
            int32_t id_cpu;
            leer_buffer(paquete->buffer, &id_cpu, sizeof(int32_t));
            // Agrega socket de CPU a la lista
            list_add(lista_cpus, &socket_cliente);
            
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

void* atender_cpu(void * arg){
    t_data_cpu* cpu = (t_data_cpu*)arg;
    int socket_cpu = cpu->socket;
    int id_cpu = cpu->id;

    while(1){
        t_paquete *paquete = recibir_paquete(socket_cpu);
        
        switch (paquete->codigo_operacion)
        {
        case KERNEL_SCHEDULER_HANDSHAKE:
            break;
        default:
            break;
        }

        liberar_paquete(paquete);
    }
}   


void* atender_memory_stick(void* arg){
    
    int* socket_memory_stick = (int*)arg;

    while(true){
        t_paquete *paquete = recibir_paquete(*socket_memory_stick);
        switch (paquete->codigo_operacion)
        {
        case KERNEL_SCHEDULER_HANDSHAKE:
            break;
        default:
            break;
        }

        liberar_paquete(paquete);
    }
}