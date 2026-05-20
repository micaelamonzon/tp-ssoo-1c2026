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
        
        if(!paquete) continue;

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
            t_data_memory_stick* nuevo_m_s = malloc(sizeof(t_data_memory_stick));
          
            leer_buffer(paquete->buffer, &(nuevo_m_s->tamano), sizeof(uint32_t));
            
            //Leer IP
            uint32_t tamano_ip;
            leer_buffer(paquete->buffer, &tamano_ip, sizeof(uint32_t));
            nuevo_m_s->ip=malloc(tamano_ip);
            leer_buffer(paquete->buffer,nuevo_m_s->ip, tamano_ip);

            //Leer Puerto
            uint32_t tamano_puerto;
            leer_buffer(paquete->buffer, &tamano_puerto, sizeof(uint32_t));
            nuevo_m_s->puerto = malloc(tamano_puerto);
            leer_buffer(paquete->buffer,nuevo_m_s->puerto, tamano_puerto);         

            //Socket  
            nuevo_m_s->socket = socket_cliente;
            total_memoria +=nuevo_m_s->tamano;

            log_info(logger, "Memory Stick conectada con %d bytes. Puerto: [%s]. IP: [%s].", nuevo_m_s->tamano, nuevo_m_s->puerto,nuevo_m_s->ip);

            // Agrega data de memory stick a la lista global
            pthread_mutex_lock(&mutex_lista_memory_sticks);
            list_add(lista_data_memory_sticks, nuevo_m_s);
            pthread_mutex_unlock(&mutex_lista_memory_sticks);

            pthread_create(&(nuevo_m_s->hilo_memory_stick),NULL, atender_memory_stick, nuevo_m_s);

            break;
        case CPU_HANDSHAKE:
            t_data_cpu* nueva_cpu = malloc(sizeof(t_data_cpu));

            leer_buffer(paquete->buffer, &(nueva_cpu->id), sizeof(uint32_t));
           
            nueva_cpu->socket = socket_cliente;
            
            
            // Agrega data de CPU a la lista
            pthread_mutex_lock(&mutex_lista_cpus);
            list_add(lista_data_cpus, nueva_cpu);
            pthread_mutex_unlock(&mutex_lista_cpus);
            
            pthread_create(&(nueva_cpu->hilo_cpu), NULL, atender_cpu, nueva_cpu);

            log_info(logger, "CPU %d Conectada", nueva_cpu->id);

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
    
    t_data_memory_stick* data = (t_data_memory_stick*)arg;

    while(1){
        t_paquete *paquete = recibir_paquete(data->socket);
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