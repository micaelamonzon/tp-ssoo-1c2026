#include "atender_clientes.h"

void* identificar_clientes(void *args){
    while(1)
    {
        int socket_cliente = esperar_cliente(socket_kernel_memory);
        if (socket_cliente == -1)
        {
            fprintf(stderr, "Hubo un error al tratar de conectar con un cliente.\n");
            exit(EXIT_FAILURE);
        }

        t_paquete *paquete = recibir_paquete(socket_cliente);

        t_confirmacion resultado;

        switch (paquete->codigo_operacion){
        case KERNEL_SCHEDULER_HANDSHAKE:
            socket_kernel_scheduler = socket_cliente;
            log_info(logger, "## Kernel Scheduler Conectado - FD del socket: %d", socket_kernel_scheduler);

            pthread_create(&hilo_scheduler, NULL, atender_scheduler, NULL);

            break;

        case SWAP_HANDSHAKE:
            socket_swap = socket_cliente;
            log_info(logger, "SWAP Conectado - FD del socket: %d",socket_swap);
            
            pthread_create(&hilo_swap, NULL, atender_swap, NULL);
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
            log_info(logger, "Mensaje Desconocido para el contexto de conexión de módulos.");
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
        case OK:
            break;
        default:
            break;
        }

        liberar_paquete(paquete);
    }
}   


void* atender_memory_stick(void* arg){
    
    int* socket_memory_stick = (int*)arg;

    while(1){
        t_paquete *paquete = recibir_paquete(*socket_memory_stick);
        switch (paquete->codigo_operacion){
        case OK:
            break;
        default:
            break;
        }

        liberar_paquete(paquete);
    }
}

void* atender_scheduler(void* arg){
    while(1){
        t_paquete *paquete = recibir_paquete(socket_kernel_scheduler);
        switch (paquete->codigo_operacion){
        case OK:
            break;
        default:
            break;
        }

        liberar_paquete(paquete);
    }    
}

void* atender_swap(void* arg){
    while(1){
        t_paquete *paquete = recibir_paquete(socket_swap);
        switch (paquete->codigo_operacion){
        case OK:
            break;
        default:
            break;
        }

        liberar_paquete(paquete);
    }    
}