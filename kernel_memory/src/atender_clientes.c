void atender_cpu(void * arg){
    (t_data_cpu*)arg;
    int socket_cpu = arg->socket;
    int id_cpu = arg->id_cpu;

    while(true){
        t_paquete *paquete = recibir_paquete(socket_cliente);
        
        switch (paquete->codigo_operacion)
        {
        case K_SCHEDULER_HANDSHAKE:
            break;
        default:
            break;
        }

        liberar_paquete(paquete);
    }
}   


void atender_memory_stick(void* arg){
    (int*)arg;
    int socket_memory_stick = arg;

    while(true){
        t_paquete *paquete = recibir_paquete(socket_memory_stick);
        switch (paquete->codigo_operacion)
        {
        case K_SCHEDULER_HANDSHAKE:
            break;
        default:
            break;
        }

        liberar_paquete(paquete);
    }
}