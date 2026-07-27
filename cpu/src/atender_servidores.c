#include "atender_servidores.h"

static void manejar_desconexion_memory_stick(t_data_memory_stick* memory_stick) {
    pthread_mutex_lock(&mutex_lista_memory_sticks);
    list_remove_element(lista_data_memory_sticks, memory_stick);
    pthread_mutex_unlock(&mutex_lista_memory_sticks);

    close(memory_stick->socket);
    memory_stick->conectado = false;
    memory_stick->respuesta_pendiente = NULL;
    sem_post(&memory_stick->sem_respuesta);
}

void conexion_kernel_scheduler() {
    socket_kernel_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    if (socket_kernel_scheduler == -1) {
        log_error(logger, "No se pudo conectar al Kernel Scheduler");
        exit(EXIT_FAILURE);
    }

    handshake(socket_kernel_scheduler);
    log_info(logger, "Conectado a Kernel Scheduler.");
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

// Devuelve el socket 
int conexion_memory_stick(char* ip, char* puerto){
    int socket_memory_stick = crear_conexion(ip, puerto);
    if (socket_memory_stick == -1) {
        log_error(logger, "No se pudo conectar al Memory Stick. %s",strerror(errno));
        exit(EXIT_FAILURE);
    }
    handshake(socket_memory_stick);
    log_info(logger, "Conectado a Memory Stick.");

    return socket_memory_stick;
}

void handshake(int socket) {
    t_paquete* paquete = crear_paquete(CPU_HANDSHAKE);
    paquete->buffer = crear_buffer(sizeof(int32_t));
    anadir_a_buffer(paquete->buffer, &id_cpu, sizeof(int32_t));
    enviar_paquete(paquete, socket);
}

void* atender_kernel_memory(void* args){
    while(1){
        t_paquete *paquete = recibir_paquete(socket_kernel_memory);
        if(paquete==NULL){
            log_error(logger, "Se desconectó inesperadamente el Kernel Memory.");
            exit(EXIT_FAILURE);
        }

        switch (paquete->codigo_operacion)
        {  
        case ENVIO_TAM_MAX: {
            log_debug(logger, "Se recibio [ENVIO_TAM_MAX]");
            leer_buffer(paquete->buffer, &tam_max_segmento, sizeof(uint16_t));
            log_info(logger, "Se recibió el tamaño máximo de segmento: %u", tam_max_segmento);
            liberar_paquete(paquete);
            /*Recién acá es seguro empezar a traducir direcciones (mmu_traducir divide por tam_max_segmento).
            Se avisa a main() para que no habilite la conexión con el Kernel Scheduler antes de esto*/
            sem_post(&sem_tam_max);
            break;
        }
        case ENVIO_MEMORY_STICK:{
            t_data_memory_stick* nuevo_ms = malloc(sizeof(t_data_memory_stick));
            
            leer_buffer(paquete->buffer, &(nuevo_ms->tamano), sizeof(uint32_t));
            
            //Leer IP
            uint32_t tamano_ip;
            leer_buffer(paquete->buffer, &tamano_ip, sizeof(uint32_t));
            nuevo_ms->ip = malloc(tamano_ip);
            leer_buffer(paquete->buffer, nuevo_ms->ip, tamano_ip);

            //Leer Puerto
            uint32_t tamano_puerto;
            leer_buffer(paquete->buffer, &tamano_puerto, sizeof(uint32_t));
            nuevo_ms->puerto = malloc(tamano_puerto);
            leer_buffer(paquete->buffer, nuevo_ms->puerto, tamano_puerto);     

            nuevo_ms->socket = conexion_memory_stick(nuevo_ms->ip, nuevo_ms->puerto);

            agregar_memory_stick(nuevo_ms, lista_data_memory_sticks, &mutex_lista_memory_sticks);

            log_info(logger, "Memory Stick conectada con %d bytes. Puerto: [%s]. IP: [%s].", nuevo_ms->tamano, nuevo_ms->puerto, nuevo_ms->ip);

            pthread_create(&(nuevo_ms->hilo_memory_stick), NULL, atender_memory_stick, nuevo_ms);
            pthread_detach(nuevo_ms->hilo_memory_stick);
            liberar_paquete(paquete);
            break;
        }
        case ENVIAR_CONTEXTO: {
            pthread_mutex_lock(&mutex_contexto);
            leer_paquete_registros(paquete, &(contexto_recibido.valores));
            liberar_tabla_segmentos(&contexto_recibido.tabla_segmentos);
            contexto_recibido.tabla_segmentos = leer_paquete_tabla_segmentos(paquete);
            contexto_recibido.seg_fault = false;
            pthread_mutex_unlock(&mutex_contexto);

            liberar_paquete(paquete);
            sem_post(&sem_contexto);
            break;
        }
        case ACTUALIZAR_CONTEXTO_OK: {
            /*El Kernel Memory confirma que ya guardó el contexto actualizado.
            Recién acá es seguro avisarle al Kernel Scheduler que el proceso quedó libre,
            para evitar que lo redespache y otra CPU pida un contexto desactualizado*/
            uint32_t pid_confirmado;
            leer_buffer(paquete->buffer, &pid_confirmado, sizeof(uint32_t));
            log_debug(logger, "PID <%d>: Se confirmó la actualización del contexto.", pid_confirmado);

            liberar_paquete(paquete);
            sem_post(&sem_contexto_actualizado);
            break;
        }
        case SIG_INSTRUCCION: {
            char* nueva = extraer_buffer(paquete->buffer);
            liberar_paquete(paquete);

            pthread_mutex_lock(&mutex_instruccion);
            instruccion_recibida = nueva;
            pthread_mutex_unlock(&mutex_instruccion);

            sem_post(&sem_fetch);
             break;
        }
        case SIN_INSTRUCCION: {
            leer_pid_de_paquete(paquete); //TODO borrar si lo sacan del otro lado, osea del KM

            pthread_mutex_lock(&mutex_instruccion);
            instruccion_recibida = NULL;   //Señal de "no hay instrucción"
            pthread_mutex_unlock(&mutex_instruccion);

            sem_post(&sem_fetch);
            break;
        }
        default:
            log_error(logger, "Llegó un mensaje desconocido del Kernel Memory. Mensaje: %d", paquete->codigo_operacion);
            liberar_paquete(paquete);
            exit(EXIT_FAILURE);
        }
    }
}

void* atender_kernel_scheduler(void* args){
    while(1){
        t_paquete *paquete = recibir_paquete(socket_kernel_scheduler);
        if(paquete == NULL){
            log_error(logger, "Se desconectó inesperadamente el Kernel Scheduler.");
            exit(EXIT_FAILURE);
        }
        switch (paquete->codigo_operacion) {
            case DESPACHAR_PROCESO: {
                uint32_t* pid = malloc(sizeof(uint32_t));
                *pid = leer_pid_de_paquete(paquete);

                /*Creamos un hilo independiente para el ciclo de instrucción para poder
                atender interrupciones del Kernel Scheduler de forma asíncrona.
                Si llamáramos ciclo_de_instruccion() directamente, este hilo quedaría
                bloqueado y no podría recibir INTERRUMPIR_PROCESO hasta que el proceso
                termine, rompiendo el desalojo por quantum y por cola más prioritaria.*/

                pthread_t hilo_ciclo;
                pthread_create(&hilo_ciclo, NULL, ciclo_de_instruccion, pid);
                pthread_detach(hilo_ciclo);
                break;
            }
            case INTERRUMPIR_PROCESO: {
                uint32_t pid = leer_pid_de_paquete(paquete);

                pthread_mutex_lock(&mutex_interrupcion);
                pid_interrumpido = pid;
                interrupcion_pendiente = true;
                pthread_mutex_unlock(&mutex_interrupcion);
                break;
            }
            default:
                log_error(logger, "Llegó un mensaje desconocido del Kernel Scheduler.");
                liberar_paquete(paquete);
                exit(EXIT_FAILURE);
        }
    }
}

void* atender_memory_stick(void* args) {
    t_data_memory_stick* memory_stick = (t_data_memory_stick*) args;

    while (1) {
        t_paquete* paquete = recibir_paquete(memory_stick->socket);

        if (paquete == NULL) {
            manejar_desconexion_memory_stick(memory_stick);
            return NULL;
        }

        switch (paquete->codigo_operacion) {
            case LEER_MEM_OK:
            case ESCRIBIR_MEM_OK:
            case ACCESO_MEM_ERROR:
                //Dispatch: dejar el paquete para quien lo está esperando
                memory_stick->respuesta_pendiente = paquete;
                sem_post(&memory_stick->sem_respuesta);
                break;

            default:
                log_warning(logger, "Paquete inesperado del Memory Stick (op=%d)", paquete->codigo_operacion);
                liberar_paquete(paquete);
                break;
        }
    }
}