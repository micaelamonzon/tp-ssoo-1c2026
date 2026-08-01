#include "atender_clientes.h"

static void notificar_corrupcion_memoria(t_data_memory_stick* memory_stick) {
    log_error(logger, "Memory Stick desconectado - Memoria corrupta");

    pthread_mutex_lock(&mutex_lista_memory_sticks);
    list_remove_element(lista_data_memory_sticks, memory_stick);
    pthread_mutex_unlock(&mutex_lista_memory_sticks);

    t_paquete* aviso = crear_paquete(MEM_CORRUPT);
    aviso->buffer = crear_buffer(sizeof(uint8_t));
    uint8_t error = ERROR;
    anadir_a_buffer(aviso->buffer, &error, sizeof(uint8_t));
    enviar_paquete(aviso, socket_kernel_scheduler);

    close(memory_stick->socket);
    free(memory_stick);

    finalizar_programa();
}

void *identificar_clientes(void *args)
{


    while (1)
    {
        int socket_cliente = esperar_cliente(socket_kernel_memory);
        if (socket_cliente == -1)
        {
            log_error(logger, "Hubo un error al tratar de conectar con un cliente.\n");

            break;
        }

        t_paquete *paquete = recibir_paquete(socket_cliente);

        if (!paquete)
            continue;

        switch (paquete->codigo_operacion)
        {
        case KERNEL_SCHEDULER_HANDSHAKE:
            
            uint8_t es_notif;

            leer_buffer(paquete->buffer, &es_notif, sizeof(uint8_t));

            if (es_notif) {
                socket_kernel_scheduler_notif = socket_cliente;
                log_debug(logger, "Scheduler de Notificaciones");
                break;
            } else{
                socket_kernel_scheduler = socket_cliente;
            }
            log_info(logger, "Kernel Scheduler Conectado - FD del socket: %d", socket_kernel_scheduler);

            pthread_create(&hilo_scheduler, NULL, atender_scheduler, (void*)(intptr_t)socket_cliente);
            pthread_detach(hilo_scheduler);

            pthread_mutex_lock(&mutex_contador_clientes);
            contador_clientes++;
            pthread_mutex_unlock(&mutex_contador_clientes);

            break;

        case SWAP_HANDSHAKE:
            socket_swap = socket_cliente;
            log_info(logger, "SWAP Conectado - FD del socket: %d", socket_swap);

            uint32_t cantidad_bloques_swap;

            leer_buffer(paquete->buffer, &tamano_bloque_swap, sizeof(uint32_t));
            leer_buffer(paquete->buffer, &cantidad_bloques_swap, sizeof(uint32_t));

            //TODO: inicializar estructuras de manejo de swap
            inicializar_manejo_swap(cantidad_bloques_swap);

            /*
            pthread_create(&hilo_swap, NULL, atender_swap, NULL);
            pthread_detach(hilo_swap); 
            
            pthread_mutex_lock(&mutex_contador_clientes);
            contador_clientes++;
            pthread_mutex_unlock(&mutex_contador_clientes);*/
            
            break;

        case MEMORY_STICK_HANDSHAKE:
            t_data_memory_stick *nuevo_m_s = malloc(sizeof(t_data_memory_stick));

            leer_buffer(paquete->buffer, &(nuevo_m_s->tamano), sizeof(uint32_t));

            // Leer IP TODO Corregir esto q la lecutra de string ya lo hace
            uint32_t tamano_ip;
            leer_buffer(paquete->buffer, &tamano_ip, sizeof(uint32_t));
            nuevo_m_s->ip = malloc(tamano_ip);
            leer_buffer(paquete->buffer, nuevo_m_s->ip, tamano_ip);

            // Leer Puerto
            uint32_t tamano_puerto;
            leer_buffer(paquete->buffer, &tamano_puerto, sizeof(uint32_t));
            nuevo_m_s->puerto = malloc(tamano_puerto);
            leer_buffer(paquete->buffer, nuevo_m_s->puerto, tamano_puerto);

            // Socket
            nuevo_m_s->socket = socket_cliente;
            // total_memoria +=nuevo_m_s->tamano;
            
            crear_hueco(total_memoria(),total_memoria() + nuevo_m_s->tamano -1 );

            log_info(logger, "Memory Stick conectada con %d bytes. Puerto: [%s]. IP: [%s].", nuevo_m_s->tamano, nuevo_m_s->puerto, nuevo_m_s->ip);

            // Agrega data de memory stick a la lista global
            agregar_memory_stick(nuevo_m_s , lista_data_memory_sticks, &mutex_lista_memory_sticks);

            enviar_nuevo_memory_stick(nuevo_m_s);

            pthread_create(&nuevo_m_s->hilo_memory_stick, NULL, atender_memory_stick, nuevo_m_s);
            pthread_detach(nuevo_m_s->hilo_memory_stick);
            
            pthread_mutex_lock(&mutex_contador_clientes);
            contador_clientes+=1;
            pthread_mutex_unlock(&mutex_contador_clientes);
            
            enviar_solicitud_desuspension();
            
            break;
        case CPU_HANDSHAKE:

            t_data_cpu *nueva_cpu = malloc(sizeof(t_data_cpu));

            leer_buffer(paquete->buffer, &(nueva_cpu->id), sizeof(uint32_t));

            nueva_cpu->socket = socket_cliente;

            log_info(logger, "Enviando tamaño máximo a la CPU");
            enviar_tamano_max_segmento(socket_cliente);

            log_info(logger, "Enviando Memory Sticks a CPU");
            enviar_memory_sticks_iniciales(socket_cliente);

            // Agrega data de CPU a la lista
            pthread_mutex_lock(&mutex_lista_cpus);
            list_add(lista_data_cpus, nueva_cpu);
            pthread_mutex_unlock(&mutex_lista_cpus);

            pthread_create(&(nueva_cpu->hilo_cpu), NULL, atender_cpu, nueva_cpu);
            pthread_detach(nueva_cpu->hilo_cpu);
            
            log_info(logger, "CPU %d Conectada", nueva_cpu->id);
            
            pthread_mutex_lock(&mutex_contador_clientes);
            contador_clientes+=1;
            pthread_mutex_unlock(&mutex_contador_clientes);            

            break;

        default:
            log_info(logger, "Mensaje Desconocido para el contexto de conexión de módulos.");
            break;
        }

        liberar_paquete(paquete); // faltaba: el paquete del handshake nunca se liberaba (leak reportado por Valgrind)

    }

    for(int i = 0; i < contador_clientes; i++){
        sem_wait(&finalizar);
    }

    return NULL;
}

void *atender_cpu(void *arg)
{
    t_data_cpu *cpu = (t_data_cpu *)arg;
    int socket_cpu = cpu->socket;
    int id_cpu = cpu->id;
    

    while (1)
    {
        t_paquete *paquete = recibir_paquete(socket_cpu);
        
        if(paquete != NULL){
         
        switch (paquete->codigo_operacion)
        {
        case SOLICITAR_CONTEXTO: {
            uint32_t pid;
            leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
            t_proceso_memoria *proceso = buscar_proceso(pid);

            log_info(logger, "Se solicita el contexto del proceso %d", pid);
            
            if(!proceso){
                log_error(logger, "No hay proceso con ese PID");
                break;
            }

            t_paquete *paquete_aux = crear_paquete(ENVIAR_CONTEXTO);
            log_info(logger, "Enviando Contexto del proceso <%d>", pid);
            
            pthread_mutex_lock(&(proceso->mutex_proceso));
            
            paquete_aux->buffer = crear_buffer(tamano_buffer_registros()+tamano_buffer_tabla_segmentos(proceso)+sizeof(uint32_t)); // por ultimo agrega el tamaño de la cantidad indicada
            anadir_paquete_registros(paquete_aux, proceso->registros);
            anadir_paquete_tabla_segmentos(paquete_aux, proceso->tabla_de_segmentos);
            
            log_debug(logger, "Se envian %d segmentos en el contexto", list_size(proceso->tabla_de_segmentos));
            pthread_mutex_unlock(&proceso->mutex_proceso);
            
            enviar_paquete(paquete_aux, socket_cpu);

            log_info(logger, "Se envio el contexto del proceso %u",pid);
            // TODO PRueba
            break;
        }
        case ACTUALIZAR_CONTEXTO: {
            uint32_t pid;
            leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
            t_proceso_memoria *proceso = buscar_proceso(pid);

            actualizar_contexto(proceso, paquete);
            log_info(logger, "Se actualizo el contexto del proceso %u",pid);

            /*Se confirma a la CPU que el contexto ya quedó guardado. Si no se confirmara,
            la CPU podría avisarle al Kernel Scheduler que el proceso está libre (por otro
            socket, sin relación de orden con este) y el Scheduler podría redespacharlo a
            otra CPU que pida el contexto (SOLICITAR_CONTEXTO) antes de que este mensaje
            se haya procesado, recibiendo registros desactualizados*/

            t_paquete *ack = crear_paquete_con_pid(ACTUALIZAR_CONTEXTO_OK, pid);
            enviar_paquete(ack, socket_cpu);
            break;
        }
        case FETCH_INSTRUCCION:
        {
            uint32_t pid;
            uint32_t pc;
            leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
            leer_buffer(paquete->buffer, &pc, sizeof(uint32_t));

            log_debug(logger, "El proceso <%d> solicitó la instrucción %d.", pid, pc);

            t_proceso_memoria *proceso = buscar_proceso(pid);
            if (proceso != NULL)
            {
                char *instruccion = buscar_sig_instruccion(proceso, pc, 50);

                usleep(instruction_delay * 1000);

                if (instruccion == NULL)
                {

                    t_paquete *paquete_aux = crear_paquete(SIN_INSTRUCCION);
                    paquete_aux->buffer = crear_buffer(sizeof(uint32_t));

                    anadir_a_buffer(paquete_aux->buffer, &pid, sizeof(uint32_t));

                    enviar_paquete(paquete_aux, socket_cpu);

                    free(instruccion);
                    log_info(logger, " [KERNEL MEMORY] PID: <%u> - NO Obtuvo instrucción con Path: <%s>",pid, proceso->path_instrucciones);
                    break;
                }
                t_paquete *paquete_aux = crear_paquete(SIG_INSTRUCCION);
                paquete_aux->buffer = crear_buffer(sizeof(uint32_t) + strlen(instruccion) + 1 );
                aniadir_buffer_string(paquete_aux->buffer, instruccion);
                log_info(logger, "PID: <%u> - Obtuvo instrucción: <%u> - Instrucción: <%s> Path:<%s>",pid, pc , instruccion, proceso->path_instrucciones);
                free(instruccion);
                enviar_paquete(paquete_aux, socket_cpu);

                break;
            }
            log_info(logger, " [KERNEL MEMORY] NO Obtuvo Proceso PID: <%u>",pid);
            break;
        }
        default:
            break;
        }

        liberar_paquete(paquete);

        } else {

            log_info(logger, "CPU [%d] desconectada.", id_cpu);

            if(lista_data_cpus){
                liberar_data_cpu(cpu);
            }
            
            sem_post(&finalizar);

            return NULL;
        }
    }
    
}

void* atender_memory_stick(void* args) {
    t_data_memory_stick* memory_stick = (t_data_memory_stick*) args;

    while (1)
    {
        t_paquete *paquete = recibir_paquete(memory_stick->socket);
        if (paquete == NULL)
        {

            if(!sistema_corrupto){
                // Corrupción de Memoria
                t_paquete *autodestruccion = crear_paquete(MEM_CORRUPT);
                uint8_t error = ERROR;

                autodestruccion->buffer = crear_buffer(sizeof(uint8_t));
                anadir_a_buffer(autodestruccion->buffer, &error, sizeof(uint8_t));

                enviar_paquete(autodestruccion, socket_kernel_scheduler_notif);
                
                log_error(logger, "Corrupción de Memoria. Finalizando Sistema.");
                

            } 

            sem_post(&finalizar);
            return NULL;


        } else {

        switch (paquete->codigo_operacion) {
            case LEER_MEM_OK:
            case ESCRIBIR_MEM_OK:
            case ACCESO_MEM_ERROR:
                pthread_mutex_lock(&(memory_stick->mutex_acceso_memory_stick));
                memory_stick->respuesta_pendiente = paquete;
                pthread_mutex_unlock(&(memory_stick->mutex_acceso_memory_stick));
                log_debug(logger, "Envio respuesta %d por semáforo", paquete->codigo_operacion);
                sem_post(&memory_stick->sem_respuesta);
                break;
            default:
                log_warning(logger, "Paquete inesperado del Memory Stick (op=%d)", paquete->codigo_operacion);
                liberar_paquete(paquete);
                break;
        }
        }
    }
}

void *atender_scheduler(void *arg)
{
    int socket = (int)(intptr_t) arg;
    while (1)
    {   
        //Varios casos utilizan estan mismas variables, así que las defino anteriormente
        uint32_t pid, id, dir, tamano_contenido, tamano;
        char* contenido;
        t_paquete *paquete = recibir_paquete(socket);

        if(paquete==NULL){
            log_error(logger, "Se desconectó inesperadamente el Kernel Scheduler.");
            pthread_mutex_lock(&mutex_finalizar_proceso);
            if(!sistema_corrupto){
                sistema_corrupto = true;
                finalizar_programa();
            }
            pthread_mutex_unlock(&mutex_finalizar_proceso);

            sem_post(&finalizar);
            return NULL;

        } else {
        switch (paquete->codigo_operacion)
        {
        case INIT_PROC: {
            log_debug(logger, "Se solicita la creación de un proceso");
            t_proceso_memoria *nuevo_proceso = crear_proceso(paquete);

            agregar_proceso_lista(nuevo_proceso);
            log_info(logger, "PID: %d - Proceso Creado", nuevo_proceso->pid);

            log_debug(logger,"Se envía confirmación de proceso creado al Kernel Scheduler");

            t_paquete* confirmacion_proceso = crear_paquete(OK);
            confirmacion_proceso->buffer = crear_buffer(sizeof(uint32_t));
            anadir_a_buffer(confirmacion_proceso->buffer, &nuevo_proceso->pid, sizeof(uint32_t));

            enviar_paquete(confirmacion_proceso, socket);

            break;
        }
        case CREAR_SEGMENTO: {
            log_debug(logger, "Llegó una solicitud para crear un segmento");

            // Paquete con: PID, ID segmento y tamaño
            leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
            leer_buffer(paquete->buffer, &id, sizeof(uint32_t));
            leer_buffer(paquete->buffer, &tamano, sizeof(uint32_t));
            log_debug(logger, "Se intenta crear el segmento <%d> de tamaño %d", id, tamano);

            //TODO: duda, les tengo que mandar la data denuevo?
            log_debug(logger, "Hay un total de %d Memoria Libre.", total_memoria_disponible());
            if(tamano > total_memoria_disponible()){
                t_paquete* nuevo_paquete = crear_paquete(MEMORIA_INSUFICIENTE);
                enviar_paquete(nuevo_paquete, socket);
                log_error(logger, "No hay memoria suficiente para crear segmento %u  del proceso %u", id, pid);
                
                break;
            }
            
            
            // Selecionar hueco
            t_hueco* hueco_disponible = seleccionar_hueco(tamano);
            if(!hueco_disponible){ // envia pedido de desalojo para compactar si no hay hueco
                t_paquete* nuevo_paquete = crear_paquete(DESALOJAR_PROCESOS);
                enviar_paquete(nuevo_paquete, socket);
                log_info(logger, "Es necesario compactar, se envia pedido de desalojo de los procesos");

                break;
            }

            crear_segmento(pid, id, tamano, hueco_disponible->base);
            
            //mod mapa segmentos
            agregar_mapa_segmentos(pid, id, tamano, hueco_disponible->base);

            //Lo ocupa si hay
            ocupar_hueco(hueco_disponible, tamano);

            t_paquete* nuevo_paquete = crear_paquete(OK);
            enviar_paquete(nuevo_paquete, socket);

            log_info(logger, "PID: %u - Segmento Creado %u - Tamaño: %u", pid, id, tamano);

            break;
        }
        case ELIMINAR_SEGMENTO: 
            // Paquete con: PID, ID segmento
            leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
            leer_buffer(paquete->buffer, &id, sizeof(uint32_t));
            
            t_proceso_memoria* proc_aux= buscar_proceso(pid);
            t_segmento* seg_aux = buscar_segmento(proc_aux->tabla_de_segmentos, &proc_aux->mutex_proceso, id);
            if(seg_aux == NULL){
                log_error(logger, "No existe un segmento de ID %u para el proceso %u", id, pid);
                break;
            }

            log_debug(logger, "PID <%d> : Se intenta liberar segmento %d de tamaño %d", pid, id, (seg_aux->base+seg_aux->tamano)-1);
            crear_hueco(seg_aux->base,(seg_aux->base+seg_aux->tamano)-1);
            eliminar_mapa_segmentos(seg_aux->base);
            eliminar_segmento_individual(proc_aux, seg_aux);
            
            t_paquete* respuesta = crear_paquete(OK);
            enviar_paquete(respuesta, socket);

            enviar_solicitud_desuspension();

            break;
        case COMPACTAR: {
            //TODO sincronizacion
            compactar();

            break;
        }
        case STDIN: {
            leer_buffer(paquete->buffer,&pid,sizeof(uint32_t));
            leer_buffer(paquete->buffer,&dir,sizeof(uint32_t));
            
            uint32_t longitud;
            leer_buffer(paquete->buffer, &longitud, sizeof(uint32_t));
            char *cadena = malloc(longitud);
            leer_buffer(paquete->buffer, cadena, longitud);

            escribir_en_memoria(dir, cadena, longitud, lista_data_memory_sticks, &mutex_lista_memory_sticks);

            //Le avisa al KS que ya está
            free(cadena);

            t_paquete* paquete_ok = crear_paquete(OK);
            enviar_paquete(paquete_ok, socket);
            break;
        }
        case STDOUT: {

            leer_buffer(paquete->buffer,&pid,sizeof(uint32_t));
            leer_buffer(paquete->buffer,&dir,sizeof(uint32_t));
            leer_buffer(paquete->buffer,&tamano_contenido,sizeof(uint32_t));

            contenido = leer_de_memoria(dir, tamano_contenido, lista_data_memory_sticks, &mutex_lista_memory_sticks);            

             if (contenido == NULL) {
                log_error(logger, "PID %u - No se pudo leer memoria en dirección %u para STDOUT", pid, dir);
                break;
                }

            //Arma paquete para mandarle a KS
            t_paquete* paquete_stdout = crear_paquete(OK);
            paquete_stdout->buffer = crear_buffer(tamano_contenido);
            anadir_a_buffer(paquete_stdout->buffer, contenido, tamano_contenido);

            enviar_paquete(paquete_stdout, socket_kernel_scheduler);
            free(contenido);
            break;
        }
        case SUSP_PROCESO: {
            leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));

            log_debug(logger, "Se pidio la suspension del proceso %d", pid);

            // Libero memoria asociada al proceso
            crear_hueco_proceso_suspendido(pid);
            eliminar_mapa_segmentos_proceso(pid);
            suspender_proceso(pid);

            suspender_proceso(pid);

            t_paquete* paquete_ok = crear_paquete(OK);
            enviar_paquete(paquete_ok, socket);
            break;
        }
        case DESUSP_PROCESO: {
            leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
            restaurar_proceso(pid);

            t_paquete* paquete_ok = crear_paquete(OK);
            enviar_paquete(paquete_ok, socket);
            break;
        }
        case FINALIZAR_PROCESO:
            leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
            int indice= buscar_indice_proceso(pid);
            if (indice==-1){
                log_error(logger,"no se encontro indice de proceso %u", pid);
                break;
            }
                pthread_mutex_lock(&mutex_lista_procesos);
                list_remove_and_destroy_element(lista_procesos, indice, finalizar_proceso);
                pthread_mutex_unlock(&mutex_lista_procesos);

                enviar_solicitud_desuspension();

            break;
        default:{
            break;
        }

        }
        liberar_paquete(paquete);
        
        }
    

}

    close(socket);
    sem_post(&finalizar);
    return NULL;

}




void *atender_swap(void *arg)
{
    while (1)
    {
        t_paquete *paquete = recibir_paquete(socket_swap);

        if(paquete == NULL){
            log_error(logger, "Se desconectó el SWAP");

            sem_post(&finalizar);
            return NULL;

        } else {
            switch (paquete->codigo_operacion)
            {
            case RESP_LEER_SWAP:
                /*char* contenido;
                contenido = leer_buffer_string(paquete->buffer);*/ //TODO: sacar
                break;

            case ERROR_LEER_SWAP:
                log_error(logger, "Hubo un error al tratar de leer un Bloque SWAP");
                break;
            case RESP_ESCRIBIR_SWAP_OK:
                
                log_info(logger, "Se escribió correctamente en SWAP");
                break;
            case RESP_ESCRIBIR_SWAP_ERROR:
                log_error(logger, "Hubo un error y no se escribió correctamente en SWAP");
                break;
            default:
                break;
            }

        }
        
    }
}

void enviar_memory_sticks_iniciales(int socket)
{
    pthread_mutex_lock(&mutex_lista_memory_sticks);
    t_list_iterator *iterador = list_iterator_create(lista_data_memory_sticks);

    while (list_iterator_has_next(iterador))
    {
        t_data_memory_stick *ms = list_iterator_next(iterador);

        uint32_t tamanio_ip = strlen(ms->ip) + 1;
        uint32_t tamanio_puerto = strlen(ms->puerto) + 1;
        // Tamaño + puerto + ip
        uint32_t buffer_size = sizeof(uint32_t) * 3 + tamanio_ip + tamanio_puerto;

        t_paquete *envio_ms = crear_paquete(ENVIO_MEMORY_STICK);
        envio_ms->buffer = crear_buffer(buffer_size);

        anadir_a_buffer(envio_ms->buffer, &(ms->tamano), sizeof(uint32_t));
        anadir_a_buffer(envio_ms->buffer, &tamanio_ip, sizeof(uint32_t));
        anadir_a_buffer(envio_ms->buffer, ms->ip, tamanio_ip);
        anadir_a_buffer(envio_ms->buffer, &tamanio_puerto, sizeof(uint32_t));
        anadir_a_buffer(envio_ms->buffer, ms->puerto, tamanio_puerto);

        enviar_paquete(envio_ms, socket);

    }

    list_iterator_destroy(iterador);
    
    pthread_mutex_unlock(&mutex_lista_memory_sticks);

}

void enviar_nuevo_memory_stick(t_data_memory_stick *ms)
{   
    // El iterador apunta a la lista, así que es correcto pensar que hay que lockear la lista
    log_debug(logger, "Enviando datos de Memory Stick a las CPUs disponibles.");

    pthread_mutex_lock(&mutex_lista_cpus);

    t_list_iterator *iterador = list_iterator_create(lista_data_cpus);
    if (list_is_empty(lista_data_cpus))
    {
        log_debug(logger, "No hay CPUs por el momento.");

        list_iterator_destroy(iterador);
        pthread_mutex_unlock(&mutex_lista_cpus);
        return;
    }
    else
    {
        log_debug(logger, "Ya hay CPUs.");
    }
    while (list_iterator_has_next(iterador))
    {

        t_data_cpu *cpu = list_iterator_next(iterador);

        uint32_t tamanio_ip = strlen(ms->ip) + 1;
        uint32_t tamanio_puerto = strlen(ms->puerto) + 1;
        // Tamaño + puerto + ip
        uint32_t buffer_size = sizeof(uint32_t) * 3 + tamanio_ip + tamanio_puerto;

        t_paquete *envio_ms = crear_paquete(ENVIO_MEMORY_STICK);
        envio_ms->buffer = crear_buffer(buffer_size);

        anadir_a_buffer(envio_ms->buffer, &(ms->tamano), sizeof(uint32_t));
        anadir_a_buffer(envio_ms->buffer, &tamanio_ip, sizeof(uint32_t));
        anadir_a_buffer(envio_ms->buffer, ms->ip, tamanio_ip);
        anadir_a_buffer(envio_ms->buffer, &tamanio_puerto, sizeof(uint32_t));
        anadir_a_buffer(envio_ms->buffer, ms->puerto, tamanio_puerto);

        enviar_paquete(envio_ms, cpu->socket);
    }
    list_iterator_destroy(iterador);
    pthread_mutex_unlock(&mutex_lista_cpus);

    return;
}

void enviar_tamano_max_segmento(int socket_cliente)
{
    t_paquete *envio_ms = crear_paquete(ENVIO_TAM_MAX);

    uint32_t buffer_size = sizeof(uint16_t);
    envio_ms->buffer = crear_buffer(buffer_size);
    anadir_a_buffer(envio_ms->buffer, &segment_max_size, buffer_size);
    enviar_paquete(envio_ms, socket_cliente);
}
