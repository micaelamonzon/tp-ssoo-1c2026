#include "main.h"

// Kernel Scheduler es Cliente y Servidor a la vez
int main(int argc, char* argv[]) {
    obtenerConfig();

    logger = log_create("kernel_scheduler.log", "KERNEL_SCHEDULER", 1, log_level);
    int socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    
    if(socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }
    log_info(logger, "Kernel Scheduler conectado a Kernel Memory");

    
    log_info(logger, "Se conecto con la CPU ");

    int socket_servidor = iniciar_servidor(ip_kernel_scheduler, puerto_kernel_scheduler);
    pthread_t hilo_cliente;

    pthread_mutex_init(&mutex_cola_new, NULL);
    pthread_mutex_init(&mutex_cola_ready, NULL);
    sem_init(&sem_procesos_en_new, 0, 0); 
    sem_init(&sem_procesos_en_ready, 0, 0);
    char* path_inicial = argv[7]; 
    if(argc<3) return EXIT_FAILURE;

    t_pcb* pcb_0 = crear_pcb(path_inicial,0,0);

    pthread_mutex_lock(&mutex_cola_new);
    list_add(cola_new,pcb_0);
    pthread_mutex_unlock(&mutex_cola_new);

    sem_post(&sem_procesos_en_new);
// Aceptar conexiones tanto CPU como IO en loop
    pthread_t hilo;
    while(1) {
        int* socket_cliente = malloc(sizeof(int));
        *socket_cliente = esperar_cliente(socket_servidor_ks);
        pthread_create(&hilo, NULL, atender_conexion, socket_cliente);
        pthread_detach(hilo);
    }

    
}

void  conexion_kernel_memory(){
    socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }

    t_paquete* paquete = crear_paquete(KERNEL_SCHEDULER_HANDSHAKE);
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

void conexion_cpu(){
    socket_cpu = esperar_cliente(socket_servidor_ks); 
    t_confirmacion confirmacion;
    t_paquete* paquete_cpu_hs = malloc(sizeof(t_paquete));
    t_buffer * buffer_cpu_hs = malloc(sizeof(t_buffer));
    paquete_cpu_hs->buffer= buffer_cpu_hs;

    recv(socket_cpu, &(paquete_cpu_hs->codigo_operacion), sizeof(uint8_t), 0);
    if(paquete_cpu_hs->codigo_operacion == CPU_HANDSHAKE){
        recv(socket_cpu, &(buffer_cpu_hs->size), sizeof(uint32_t), 0);
        printf("%d\n",buffer_cpu_hs->size);
        buffer_cpu_hs->stream = malloc(buffer_cpu_hs->size);
        recv(socket_cpu, buffer_cpu_hs->stream, buffer_cpu_hs->size, 0);

        int32_t id_cpu;
        memcpy(&(id_cpu), buffer_cpu_hs->stream, sizeof(uint32_t));

        log_info(logger, "CPU %d Conectada",id_cpu);

        confirmacion = OK;

        send(socket_cpu, handshake, tamano_paquete(paquete_cpu_hs),0);

    }    else {
        confirmacion = ERROR;
    }
    
    t_paquete* paquete_ok = crear_paquete(OK_CPU_HANDSHAKE);
    paquete_ok->buffer = crear_buffer(sizeof(int32_t)):
    anadir_a_buffer(paquete_ok->buffer, &confirmacion, sizeof(int32_t));

    enviar_paquete(paquete_ok, socket_cpu);
    
    liberar_paquete(paquete_ok);

    liberar_paquete(paquete_cpu_hs);

}

void obtenerConfig() {
    config = config_create("scheduler.config");
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    ip_kernel_scheduler = config_get_string_value(config, "IP_KERNEL_SCHEDULER");
    puerto_kernel_scheduler = config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");
}


void* atender_conexion(void* arg) {
    int socket_cliente = *(int*)arg;
    free(arg);

    t_paquete* paquete = recibir_paquete(socket_cliente);

    switch(paquete->codigo_operacion) {
        case CPU_HANDSHAKE: {
            int32_t id_cpu;
            leer_buffer(paquete->buffer, &id_cpu, sizeof(int32_t));
            log_info(logger, "## CPU %d Conectada", id_cpu);
            liberar_paquete(paquete);
            atender_cpu(socket_cliente, id_cpu);
            break;
        }
        case IO_HANDSHAKE: {
            t_tipo_io tipo;
            leer_buffer(paquete->buffer, &tipo, sizeof(t_tipo_io));
            log_info(logger, "## IO Conectada");
            liberar_paquete(paquete);
            atender_io(socket_cliente, tipo);
            break;
        }
        default:
            log_error(logger, "Conexion desconocida");
            liberar_paquete(paquete);
            close(socket_cliente);
            break;
    }

    return NULL;
}

void atender_cpu(int socket, int32_t id_cpu) {
    // acá va a ir el loop de syscalls
    log_info(logger, "Esperando mensajes de CPU %d", id_cpu);
}

void atender_io(int socket, t_tipo_io tipo) {
    // acá va a ir el loop de IO
    char* nombre = (tipo == IO_SLEEP) ? "SLEEP" :
                   (tipo == IO_STDIN) ? "STDIN" : "STDOUT";
    log_info(logger, "IO tipo %s lista", nombre);
}

// INICIALIZO LISTAS / PLANIFICADOR
// INICIANDO KERNEL SCHEDULER REAL ajre
void inicializar_planificador() {
    cola_new = list_create();
    cola_ready = list_create();
    cola_exec = list_create();
    cola_block = list_create();
    cola_susp_ready = list_create();
    cola_susp_block = list_create();
    cola_exit = list_create();
}
//-------------------------
// CREO UN PROCESO
t_pcb* crear_pcb(char* path, uint32_t prioridad, uint32_t pid){
    t_pcb* nuevo_pcb = malloc(sizeof(t_pcb));
    nuevo_pcb->pid = pid;
    nuevo_pcb->prioridad = prioridad;
    nuevo_pcb->path_instrucciones = strdup(path);
    nuevo_pcb->estado = NEW;

    // inicializo registros del cpu en 0
    memset(&(nuevo_pcb->registros),0,sizeof(t_registros_cpu));

    log_info(logger,"##(%d) Se crea el proceso - Estado: NEW", nuevo_pcb->pid);
    return nuevo_pcb;
}

void planificador_largo_plazo(){
    while(1){
        sem_wait(&sem_procesos_en_new); // hilo bloqueado hasta q alguien indique q hay un proceso en la cola NEW
        
        pthread_mutex_lock(&mutex_cola_new); // solicito mutex de la cola de los procesos nuevos, evito q dos hilos modifiquen la misma lista
        // al mismo tiempo
        t_pcb* pcb_a_admitir = list_remove(cola_new,0); // saco el primero q llega
        pthread_mutex_unlock(&mutex_cola_new);

        // cambio estado y muevo a READY
        t_estado estado_anterior = pcb_a_admitir->estado;
        pcb_a_admitir->estado=READY;

        pthread_mutex_lock(&mutex_cola_ready);
        list_add(cola_ready,pcb_a_admitir);
        pthread_mutex_unlock(&mutex_cola_ready);

        log_info(logger,"##(%d) Pasa del estado %s al estado READY",pcb_a_admitir->pid,estado_to_string(estado_anterior));

        sem_post(&sem_procesos_en_ready);
    }
}

