#include "main.h"


void finalizar_por_desconexion_km(void);

// Kernel Scheduler es Cliente y Servidor a la vez
int main(int argc, char* argv[]) {
//chequea que esté el ➜ ~ ./bin/ [Archivo Configkernel_scheduler] [Path Proceso Inicial]
//                                                                  PID 0 (identidicador del proceso 0)
    if (argc < 3) {
        switch (argc){
        case 2:
            fprintf(stderr, "No se indicó el path inicial\n");
            break;
        
        case 1:
            fprintf(stderr, "No se indicó el archivo de Configuración.\n");
            break;
        }
        return EXIT_FAILURE;
    }
    char* path_inicial = argv[2];
    obtenerConfig(argv[1]);
//-------------- CLIENTE -----------------------
    logger = log_create("kernel_scheduler.log", "KERNELSCHEDULER", true, log_level);
    socket_kernel_memory = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if(socket_kernel_memory == -1) {
        log_error(logger, "No se pudo conectar al Kernel Memory");
        exit(EXIT_FAILURE);
    }
    handshake(socket_kernel_memory);

    // nuevo canal para q el KM empuje notificaciones q no son respuesta a ningun pedido del KS
    socket_kernel_memory_notif = crear_conexion(ip_kernel_memory, puerto_kernel_memory);
    if(socket_kernel_memory_notif == -1) {
        log_error(logger, "No se pudo abrir el canal de notificaciones con Kernel Memory");
        exit(EXIT_FAILURE);
    }
    handshake_notif(socket_kernel_memory_notif);

    // Para BSOD y compactacion, escucha eventos asincroncios del KM
    pthread_t h_kernel_memory; 
    pthread_create(&h_kernel_memory,NULL,escuchar_kernel_memory,NULL); // chequear hilo (?)
    pthread_detach(h_kernel_memory);

//-------------- SERVIDOR -----------------------
    socket_servidor_ks = iniciar_servidor(ip_kernel_scheduler, puerto_kernel_scheduler);

    inicializar_planificador();
    siguiente_pid = 1;
    t_pcb* pcb_0 = crear_pcb(path_inicial,0,0);
    enviar_init_proc_a_memory(pcb_0, path_inicial); // envio pid y path a memory
    

    pthread_mutex_lock(&mutex_cola_new);
    list_add(cola_new, pcb_0);
    pthread_mutex_unlock(&mutex_cola_new);

    sem_post(&sem_procesos_en_new);

    //hilos planificadores
    pthread_t h_largo_plazo;
    pthread_t h_corto_plazo;
    pthread_t h_mediano_plazo; 
    pthread_create(&h_largo_plazo,NULL,planificador_largo_plazo,NULL);
    pthread_detach(h_largo_plazo);
    pthread_create(&h_corto_plazo,NULL,planificador_corto_plazo,NULL);
    pthread_detach(h_corto_plazo);
    pthread_create(&h_mediano_plazo,NULL,planificador_mediano_plazo,NULL); 
    pthread_detach(h_mediano_plazo);


    // Aceptar conexiones tanto CPU como IO en loop
    pthread_t hilo;
    while(1) {
        int* socket_cliente = malloc(sizeof(int));
        *socket_cliente = esperar_cliente(socket_servidor_ks);
        pthread_t hilo;
        pthread_create(&hilo, NULL, atender_conexion, socket_cliente);
        pthread_detach(hilo);
    }
}

void obtenerConfig(char* path) {
    config = config_create(path);
    ip_kernel_memory = config_get_string_value(config,"IP_KERNEL_MEMORY");
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    ip_kernel_scheduler = config_get_string_value(config, "IP_KERNEL_SCHEDULER");
    puerto_kernel_scheduler = config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");
    algoritmo_planificacion = config_get_string_value(config, "PLANIFICATION_ALGORITHM");
    rr_quantum = config_get_int_value(config, "RR_QUANTUM");
    preemption_str = config_get_string_value(config, "QUEUE_PREEMPTION");
    queue_preemption = (strcmp(preemption_str, "TRUE") == 0);
    algoritmos_por_cola = config_get_array_value(config, "QUEUES_ALGORITHMS");
    cantidad_colas = 0;
    if (algoritmos_por_cola != NULL) {
        while (algoritmos_por_cola[cantidad_colas] != NULL) {
            cantidad_colas++;
        }
    }
    suspension_timeout = config_get_int_value(config, "SUSPENSION_TIMEOUT");
}


void* atender_conexion(void* arg) {
    int socket_cliente = *(int*)arg;
    free(arg);

    t_paquete* paquete = recibir_paquete(socket_cliente);
    if(paquete == NULL) {
        log_error(logger, "Cliente no se pudo conectar/desconocido");
        close(socket_cliente);
        return NULL;       
    }    
      switch(paquete->codigo_operacion) {
        case CPU_HANDSHAKE: {
            uint32_t id_cpu;
            leer_buffer(paquete->buffer, &id_cpu, sizeof(uint32_t));
            log_info(logger, " CPU %d Conectada", id_cpu);
            liberar_paquete(paquete);
            atender_cpu(socket_cliente, id_cpu);
            break;
        }
        case IO_HANDSHAKE: {
            t_tipo_io tipo;
            leer_buffer(paquete->buffer, &tipo, sizeof(t_tipo_io));
            log_info(logger, " IO Conectada");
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
    t_cpu* cpu = malloc(sizeof(t_cpu));
    cpu->id_cpu = id_cpu;
    cpu->socket = socket;
    cpu->ocupado = false;
    cpu->proceso_actual = NULL;
    pthread_mutex_init(&cpu->mutex_estado, NULL);
    cpu->refs = 1; // referencia "de vida": la libera quien haga destruir_cpu()
    pthread_mutex_init(&cpu->mutex_refs, NULL);
    pthread_mutex_lock(&mutex_lista_cpus);
    list_add(lista_cpus, cpu);
    pthread_mutex_unlock(&mutex_lista_cpus);

    sem_post(&sem_cpus_libres); // avisás al corto plazo que hay CPU disponible
    
    //log_info(logger, " CPU %d Conectada", id_cpu); // LOG OBLIGATORIO

    // loop esperando mensajes de esa CPU
    while (1) {
        t_paquete* paquete = recibir_paquete(socket);
        if (paquete == NULL) {
            // la CPU se desconectó
            log_error(logger, "CPU %d desconectada", id_cpu);
            destruir_cpu(cpu);
            break;
        }
        switch (paquete->codigo_operacion) {
            case INIT_PROC: {
            uint32_t pid_padre;
            uint32_t prioridad;
            uint32_t largo_path;

            leer_buffer(paquete->buffer, &pid_padre, sizeof(uint32_t));
            leer_buffer(paquete->buffer, &largo_path, sizeof(uint32_t));

            char* path = malloc(largo_path);

            leer_buffer(paquete->buffer, path, largo_path);
            leer_buffer(paquete->buffer, &prioridad, sizeof(uint32_t));

            log_info(logger, " (%d) - Solicitó syscall: INIT_PROC", pid_padre);

            uint32_t nuevo_pid;
            pthread_mutex_lock(&mutex_siguiente_pid);
            nuevo_pid = siguiente_pid++;
            pthread_mutex_unlock(&mutex_siguiente_pid);

            t_pcb* nuevo_pcb = crear_pcb(path, prioridad, nuevo_pid);

            enviar_init_proc_a_memory(nuevo_pcb, path);

            pthread_mutex_lock(&mutex_cola_new);
            list_add(cola_new, nuevo_pcb);
            pthread_mutex_unlock(&mutex_cola_new);
            sem_post(&sem_procesos_en_new);

            free(path);

            liberar_cpu_y_reencolar(cpu->proceso_actual, cpu);
            break;
        }
            case PROCESO_DESALOJADO: {
                // la CPU devuelve el proceso (por quantum o interrupción)
                // leemos el PCB actualizado
                uint32_t pid;
                leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));

                // actualizamos el PCB en memoria del Scheduler
                pthread_mutex_lock(&cpu->mutex_estado);
                t_pcb* pcb = cpu->proceso_actual;
                // la CPU queda libre
                cpu->ocupado = false;
                cpu->proceso_actual = NULL;
                pthread_mutex_unlock(&cpu->mutex_estado);
                sem_post(&sem_cpus_libres);

                pcb->estado = READY;
                log_info(logger, " (%d) Pasa del estado EXEC al estado READY", pcb->pid);
                // si hay una compactación esperando confirmaciones, avisamos que esta CPU ya desalojó.
                pthread_mutex_lock(&mutex_desalojo_confirmado);
                if (compactacion_en_curso) {
                    if (strcmp(algoritmo_planificacion, "CMN") == 0) {
                            int prioridad = pcb->prioridad;
                            pthread_mutex_lock(&mutex_cola_ready);
                            list_add_in_index(colas_ready_multinivel[prioridad], 0, pcb);
                            pthread_mutex_unlock(&mutex_cola_ready);
                        } else {
                            pthread_mutex_lock(&mutex_cola_ready);
                            list_add_in_index(cola_ready, 0, pcb);
                            pthread_mutex_unlock(&mutex_cola_ready);
                        }
                        sem_post(&sem_procesos_en_ready);

                        cpus_desalojadas_confirmadas++;
                    if (cpus_desalojadas_confirmadas >= cpus_ocupadas_al_compactar) {
                        pthread_cond_broadcast(&cond_desalojo_confirmado); 
                    }

                } else {
                    agregar_a_ready(pcb);
                }
                pthread_mutex_unlock(&mutex_desalojo_confirmado);
                break;
            }

            case EXIT: {
                t_pcb* pcb = cpu->proceso_actual;
                uint32_t pid = pcb->pid; 

                liberar_mutexes_de_proceso(pcb);
                log_info(logger, "(%d) finalizó su ejecución con motivo de EXIT", pid); // usá la variable, no pcb->pid

                pthread_mutex_lock(&cpu->mutex_estado);
                cpu->ocupado = false;
                cpu->proceso_actual = NULL;
                pthread_mutex_unlock(&cpu->mutex_estado);
                sem_post(&sem_cpus_libres);

                pcb->estado = EXIT_ESTADO;
                destruir_pcb(pcb);

                notificar_fin_proceso_a_km(pid); 
                break;
            }
             case SEG_FAULT: {
                t_pcb* pcb = cpu->proceso_actual;
                int32_t pid = pcb->pid; 

                liberar_mutexes_de_proceso(pcb);

                log_info(logger, "(%d) finalizó su ejecución con motivo de SEG_FAULT", pcb->pid);

                pthread_mutex_lock(&cpu->mutex_estado);
                cpu->ocupado = false;
                cpu->proceso_actual = NULL;
                pthread_mutex_unlock(&cpu->mutex_estado);
                sem_post(&sem_cpus_libres);

                pcb->estado = EXIT_ESTADO;
                destruir_pcb(pcb); 

                notificar_fin_proceso_a_km(pcb->pid);
                break;
            }
            // ------------------ SYSCALLS ------------------
            case SLEEP: {
                uint32_t pid, tiempo;
                leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &tiempo, sizeof(uint32_t));

                log_info(logger, " (%d) - Solicitó syscall: SLEEP", pid); // LOG OBLIGATORIO

                gestionar_io_sleep(cpu->proceso_actual, cpu, tiempo);
                break;
            }

            case STDIN: {
                uint32_t pid, direccion, tamanio;
                leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &direccion, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &tamanio, sizeof(uint32_t));

                log_info(logger, " (%d) - Solicitó syscall: STDIN", pid); // LOG OBLIGATORIO
                gestionar_io_stdin(cpu-> proceso_actual, cpu, direccion, tamanio);
                break;
            }        
            
            case STDOUT: {
                uint32_t pid, direccion, tamanio;
                leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &direccion, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &tamanio, sizeof(uint32_t));

                log_info(logger, " (%d) - Solicitó syscall: STDOUT", pid);
                gestionar_io_stdout(cpu->proceso_actual, cpu, direccion, tamanio);
                break;
        }

            case MUTEX_LOCK: {
                uint32_t pid;
                uint32_t largo_nombre;
                leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &largo_nombre, sizeof(uint32_t));

                char* nombre = malloc(largo_nombre);
                leer_buffer(paquete->buffer, nombre, largo_nombre);
                t_pcb* pcb = cpu->proceso_actual;

                log_info(logger," (%d) - Solicitó syscall: MUTEX_LOCK",pid); // LOG OBLIGATORIO

                ejecutar_mutex_lock(pcb, cpu, nombre);
                free(nombre);
                break;
            }
            case MUTEX_UNLOCK: {
                t_pcb* pcb = cpu->proceso_actual; 
                uint32_t pid;
                uint32_t largo_nombre;
                leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &largo_nombre, sizeof(uint32_t));
                char* nombre = malloc(largo_nombre);
                leer_buffer(paquete->buffer, nombre, largo_nombre);

                log_info(logger, " (%d) - Solicitó syscall: MUTEX_UNLOCK", pid);

                ejecutar_mutex_unlock(pcb, nombre);
                free(nombre);
                // No forzamos al mismo proceso de vuelta a esta CPU: libera
                // la CPU y vuelve a READY a competir según el algoritmo.
                liberar_cpu_y_reencolar(pcb, cpu);
                break;
        }
            case MUTEX_CREATE: {
                uint32_t pid;
                uint32_t largo_nombre;
                leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &largo_nombre, sizeof(uint32_t));
                char* nombre = malloc(largo_nombre);
                leer_buffer(paquete->buffer, nombre, largo_nombre);

                log_info(logger, " (%d) - Solicitó syscall: MUTEX_CREATE", pid);

                t_pcb* pcb = cpu->proceso_actual;
                ejecutar_mutex_create(pcb, nombre);
                free(nombre);
                liberar_cpu_y_reencolar(pcb, cpu);
                break;
        }
            case MEM_ALLOC: {
                uint32_t pid, id_segmento, tamanio;
                leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &id_segmento, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &tamanio, sizeof(uint32_t));

                log_info(logger, "(%d) - Solicitó syscall: MEM_ALLOC", pid);

                t_pcb* pcb = cpu->proceso_actual;
                gestionar_mem_alloc(pcb, cpu, id_segmento, tamanio);
                break;
            }
            case MEM_FREE: {
                uint32_t pid, id_segmento;
                leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
                leer_buffer(paquete->buffer, &id_segmento, sizeof(uint32_t));

                log_info(logger, "(%d) - Solicitó syscall: MEM_FREE", pid);

                t_pcb* pcb = cpu->proceso_actual;
                gestionar_mem_free(pcb, cpu, id_segmento);
                break;
        }
    }

    liberar_paquete(paquete);
    }
}

void enviar_init_proc_a_memory(t_pcb* pcb, char* path) {
    
    uint32_t largo = strlen(path) + 1;

    t_paquete* paquete = crear_paquete(INIT_PROC);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2 + largo);

    anadir_a_buffer(paquete->buffer, &pcb->pid, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &largo,    sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, path,      largo);

    pthread_mutex_lock(&mutex_socket_km);
    enviar_paquete(paquete, socket_kernel_memory);
    t_paquete* respuesta = recibir_paquete(socket_kernel_memory);
    pthread_mutex_unlock(&mutex_socket_km);

    if (respuesta == NULL) {
        log_error(logger, "KM se desconectó durante INIT_PROC");
        liberar_paquete(respuesta);
        finalizar_por_desconexion_km();
        return;
    }

    if (respuesta->buffer == NULL || respuesta->buffer->size < sizeof(uint32_t)) {
        log_error(logger, "KM mandó respuesta inválida en INIT_PROC, buffer size=%d",respuesta->buffer ? (int)respuesta->buffer->size : -1);
        liberar_paquete(respuesta);
        return; 
        }
    uint32_t pid_confirmado;
    leer_buffer(respuesta->buffer, &pid_confirmado, sizeof(uint32_t));
    liberar_paquete(respuesta);

    if (pid_confirmado != pcb->pid) {
        // OJO: esto no es una desconexión de KM ni una corrupción de memoria,
        // es una desincronización de protocolo entre KS y KM. Revisar aparte
        // si corresponde seguir usando BSOD acá o un manejo propio.
        log_error(logger, "KM confirmó PID %d pero esperábamos %d",pid_confirmado, pcb->pid);
        ejecutar_BSOD();
        return;
    }

    log_debug(logger, "KM confirmó creación del proceso %d", pcb->pid);
}

void destruir_cpu(t_cpu* cpu) {
    pthread_mutex_lock(&mutex_lista_cpus);
    list_remove_element(lista_cpus, cpu);
    pthread_mutex_unlock(&mutex_lista_cpus);

    pthread_mutex_lock(&cpu->mutex_estado);
    t_pcb* pcb_en_curso = cpu->proceso_actual;
    cpu->proceso_actual = NULL;
    cpu->ocupado = false;
    pthread_mutex_unlock(&cpu->mutex_estado);

    if (pcb_en_curso != NULL) {
        liberar_mutexes_de_proceso(pcb_en_curso);
        log_error(logger, "(%d) finalizó su ejecución con motivo de CPU_DESCONECTADA", pcb_en_curso->pid);

        notificar_fin_proceso_a_km(pcb_en_curso->pid);

        pcb_en_curso->estado = EXIT_ESTADO;
        destruir_pcb(pcb_en_curso);
    }

    close(cpu->socket);
    cpu_release(cpu); // antes hacía free() directo; ahora se pospone si hay retains vivos
}

// Un hilo asincrónico (timer, planificador de corto plazo) llama esto ANTES
// de guardarse el puntero a la CPU para usarlo más allá de su propia sección crítica.
void cpu_retain(t_cpu* cpu) {
    pthread_mutex_lock(&cpu->mutex_refs);
    cpu->refs++;
    pthread_mutex_unlock(&cpu->mutex_refs);
}

// Se llama cuando ese dueño ya no necesita más el puntero. El que deja
// el contador en 0 libera de verdad (incluye la referencia "de vida").
void cpu_release(t_cpu* cpu) {
    pthread_mutex_lock(&cpu->mutex_refs);
    cpu->refs--;
    int refs_restantes = cpu->refs;
    pthread_mutex_unlock(&cpu->mutex_refs);

    if (refs_restantes == 0) {
        pthread_mutex_destroy(&cpu->mutex_estado);
        pthread_mutex_destroy(&cpu->mutex_refs);
        free(cpu);
    }
}

void atender_io(int socket, t_tipo_io tipo) {
    t_io* io = malloc(sizeof(t_io));
    io->socket  = socket;
    io->tipo    = tipo;
    io->ocupada = false;
    io->respuesta_pendiente = NULL;
    sem_init(&io->sem_respuesta, 0, 0);

    pthread_mutex_lock(&mutex_lista_ios);
    list_add(lista_ios, io);
    pthread_mutex_unlock(&mutex_lista_ios);

    char* nombre = (tipo == IO_SLEEP) ? "SLEEP" :
                   (tipo == IO_STDIN) ? "STDIN" : "STDOUT";
    log_info(logger, " IO tipo %s lista", nombre);

    // por si ya había pedidos de este tipo esperando en cola (ninguna IO
    // de este tipo estaba conectada, o todas estaban ocupadas)
    intentar_despachar_io(tipo);

    while (1) {
        t_paquete* paquete = recibir_paquete(socket);
        if (paquete == NULL) {
            // desconexion real de la IO
            log_error(logger, "IO tipo %s se desconectó", nombre);
            break;
        }
 
        switch (paquete->codigo_operacion) {
            case IO_FINALIZADA:
                io->respuesta_pendiente = paquete;
                sem_post(&io->sem_respuesta);
                break;
            default:
                log_error(logger, "Mensaje desconocido de IO tipo %s (codigo %d)", nombre, paquete->codigo_operacion);
                liberar_paquete(paquete);
                break;
        }
    }
 
    pthread_mutex_lock(&mutex_lista_ios);
    list_remove_element(lista_ios, io);
    pthread_mutex_unlock(&mutex_lista_ios);
 
    close(socket);
 
    io->respuesta_pendiente = NULL;
    sem_post(&io->sem_respuesta);
    free(io);
}

void gestionar_mem_alloc(t_pcb* pcb, t_cpu* cpu, uint32_t id_segmento, uint32_t tamano) {
    log_info(logger, "[MEM_ALLOC] Iniciando solicitud - PID: %d, Segmento ID: %u, Tamaño solicitado: %u bytes",
            pcb->pid, id_segmento, tamano);

    while (1) {
        t_paquete* pedido = crear_paquete(CREAR_SEGMENTO);
        pedido->buffer    = crear_buffer(sizeof(uint32_t) * 3);
        anadir_a_buffer(pedido->buffer, &pcb->pid,    sizeof(uint32_t));
        anadir_a_buffer(pedido->buffer, &id_segmento, sizeof(uint32_t));
        anadir_a_buffer(pedido->buffer, &tamano,      sizeof(uint32_t));

        pthread_mutex_lock(&mutex_socket_km);
        enviar_paquete(pedido, socket_kernel_memory);
        t_paquete* respuesta = recibir_paquete(socket_kernel_memory);
        pthread_mutex_unlock(&mutex_socket_km);

        if (respuesta == NULL) {
            log_error(logger, "KM se desconectó durante MEM_ALLOC");
            finalizar_por_desconexion_km();
            return;
        }

        switch (respuesta->codigo_operacion) {
            case OK:
                liberar_paquete(respuesta);
                despachar_proceso(pcb, cpu);
                return;

            case MEMORIA_INSUFICIENTE: {
                liberar_paquete(respuesta);
                log_info(logger, "(%d) - Memoria insuficiente para MEM_ALLOC, esperando liberación", pcb->pid);

                // liberamos la CPU: ya no hay nada ejecutando para este proceso
                pcb->estado = BLOCK;
                pthread_mutex_lock(&cpu->mutex_estado);
                cpu->ocupado = false;
                cpu->proceso_actual = NULL;
                pthread_mutex_unlock(&cpu->mutex_estado);
                sem_post(&sem_cpus_libres);

                t_pedido_mem_alloc* p = malloc(sizeof(t_pedido_mem_alloc));
                p->pcb = pcb;
                p->id_segmento = id_segmento;
                p->tamano = tamano;

                pthread_mutex_lock(&mutex_cola_mem_alloc_pendientes);
                list_add(cola_mem_alloc_pendientes, p);
                pthread_mutex_unlock(&mutex_cola_mem_alloc_pendientes);

                return; // el hilo de atender_cpu queda libre para seguir escuchando
            }

            case DESALOJAR_PROCESOS:
                liberar_paquete(respuesta);
                log_info(logger, "Inicio de compactación");
                gestionar_compactacion(cpu);
                break;

            default:
                liberar_paquete(respuesta);
                log_error(logger, "Respuesta desconocida de KM en MEM_ALLOC");
                return;
        }
    }
}

void intentar_despachar_mem_alloc(void) {
    pthread_mutex_lock(&mutex_cola_mem_alloc_pendientes);
    int i = 0;
    while (i < list_size(cola_mem_alloc_pendientes)) {
        t_pedido_mem_alloc* p = list_get(cola_mem_alloc_pendientes, i);

        t_paquete* pedido = crear_paquete(CREAR_SEGMENTO);
        pedido->buffer = crear_buffer(sizeof(uint32_t) * 3);
        anadir_a_buffer(pedido->buffer, &p->pcb->pid,    sizeof(uint32_t));
        anadir_a_buffer(pedido->buffer, &p->id_segmento, sizeof(uint32_t));
        anadir_a_buffer(pedido->buffer, &p->tamano,      sizeof(uint32_t));

        pthread_mutex_lock(&mutex_socket_km);
        enviar_paquete(pedido, socket_kernel_memory);
        t_paquete* respuesta = recibir_paquete(socket_kernel_memory);
        pthread_mutex_unlock(&mutex_socket_km);

        if (respuesta == NULL) {
            log_error(logger, "KM se desconectó durante reintento de MEM_ALLOC pendiente");
            // soltamos el mutex ANTES de disparar el shutdown: finalizar_procesos()
            // también toma mutex_cola_mem_alloc_pendientes para drenar la cola,
            // así que si lo tuviéramos tomado acá, sería auto-deadlock.
            pthread_mutex_unlock(&mutex_cola_mem_alloc_pendientes);
            finalizar_por_desconexion_km();
            return;
        }

        if (respuesta->codigo_operacion == OK) {
            liberar_paquete(respuesta);
            list_remove(cola_mem_alloc_pendientes, i); // no incremento i
            p->pcb->estado = READY;
            agregar_a_ready(p->pcb);
            free(p);
        } else {
            liberar_paquete(respuesta);
            i++; // este no entró, probamos el siguiente
        }
    }
    pthread_mutex_unlock(&mutex_cola_mem_alloc_pendientes);
}

void gestionar_mem_free(t_pcb* pcb, t_cpu* cpu, uint32_t id_segmento) {
    t_paquete* pedido = crear_paquete(ELIMINAR_SEGMENTO);
    pedido->buffer = crear_buffer(sizeof(uint32_t) * 2);
    anadir_a_buffer(pedido->buffer, &pcb->pid,    sizeof(uint32_t));
    anadir_a_buffer(pedido->buffer, &id_segmento, sizeof(uint32_t));

    pthread_mutex_lock(&mutex_socket_km);
    enviar_paquete(pedido, socket_kernel_memory);
    t_paquete* respuesta = recibir_paquete(socket_kernel_memory);
    pthread_mutex_unlock(&mutex_socket_km);

    if (respuesta == NULL) {
        log_error(logger, "KM se desconectó durante MEM_FREE");
        finalizar_por_desconexion_km();
        return;
    }
    liberar_paquete(respuesta);

    despachar_proceso(pcb, cpu);

    sem_post(&sem_memoria_disponible);
}

// ----------------------------- PLANIFICADOR ----------------------------------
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
    cola_mem_alloc_pendientes = list_create();

    lista_mutex = list_create();
    lista_cpus = list_create();
    lista_ios = list_create();

    cola_sleep_pendientes  = list_create();
    cola_stdin_pendientes  = list_create();
    cola_stdout_pendientes = list_create();

    sem_init(&sem_procesos_en_new,   0, 0); // semaforo egoista
    sem_init(&sem_procesos_en_ready, 0, 0);
    sem_init(&sem_cpus_libres,       0, 0);
    sem_init(&sem_memoria_disponible, 0, 0); 

    pthread_mutex_init(&mutex_cola_new, NULL);
    pthread_mutex_init(&mutex_cola_ready, NULL);
    pthread_mutex_init(&mutex_lista_mutex, NULL);
    pthread_mutex_init(&mutex_cola_block, NULL);
    pthread_mutex_init(&mutex_cola_exit, NULL);
    pthread_mutex_init(&mutex_lista_cpus, NULL);
    pthread_mutex_init(&mutex_lista_ios, NULL);
    pthread_mutex_init(&mutex_cola_susp_ready, NULL); 
    pthread_mutex_init(&mutex_cola_susp_block, NULL); 
    pthread_mutex_init(&mutex_socket_km, NULL);  
    pthread_mutex_init(&mutex_siguiente_pid, NULL);
    pthread_mutex_init(&mutex_cola_sleep_pendientes, NULL);
    pthread_mutex_init(&mutex_cola_stdin_pendientes, NULL);
    pthread_mutex_init(&mutex_cola_stdout_pendientes, NULL);
    pthread_mutex_init(&mutex_sistema_finalizado, NULL);
    pthread_mutex_init(&mutex_cola_mem_alloc_pendientes, NULL);
    sistema_finalizado = false;
    km_desconectado_en_desuspension = false;

    colas_ready_multinivel = malloc(sizeof(t_list*) * cantidad_colas);
    for (int i = 0; i < cantidad_colas; i++) {
        colas_ready_multinivel[i] = list_create();
    }

    compactacion_en_curso        = false;
    cpus_desalojadas_confirmadas = 0;
    cpus_ocupadas_al_compactar   = 0;
    pthread_mutex_init(&mutex_compactacion,         NULL);
    pthread_cond_init(&cond_compactacion,           NULL);
    pthread_mutex_init(&mutex_desalojo_confirmado,  NULL);
    pthread_cond_init(&cond_desalojo_confirmado,    NULL);
}
//-------------------------
// CREO UN PROCESO
t_pcb* crear_pcb(char* path, uint32_t prioridad, uint32_t pid){
    t_pcb* nuevo_pcb = malloc(sizeof(t_pcb));
    nuevo_pcb->pid = pid;
    nuevo_pcb->prioridad = prioridad;
    nuevo_pcb->prioridad_original = prioridad;
    nuevo_pcb->path_instrucciones = string_duplicate(path);
    nuevo_pcb->estado = NEW;

    // inicializo registros del cpu en 0
    memset(&(nuevo_pcb->registros),0,sizeof(t_registros_cpu));

    nuevo_pcb->refs = 1; // referencia "de vida": la libera quien haga destruir_pcb()
    pthread_mutex_init(&nuevo_pcb->mutex_refs, NULL);

    log_info(logger,"(%d) Se crea el proceso - Estado: NEW", nuevo_pcb->pid);
    return nuevo_pcb;
}

// PLANIFICADORES
void* planificador_largo_plazo(void* arg){
    while(1){
        sem_wait(&sem_procesos_en_new); // hilo bloqueado hasta q alguien indique q hay un proceso en la cola NEW en MAIN
        
        pthread_mutex_lock(&mutex_cola_new); // solicito mutex de la cola de los procesos nuevos, evito q dos hilos modifiquen la misma lista
        // al mismo tiempo
        t_pcb* pcb_a_admitir = list_remove(cola_new,0); // saco el primero q llega
        pthread_mutex_unlock(&mutex_cola_new);

        // cambio estado y muevo a READY
        t_estado estado_anterior = pcb_a_admitir->estado;
        pcb_a_admitir->estado=READY;

        agregar_a_ready(pcb_a_admitir); // aca ya hago un sem psot

        log_info(logger,"(%d) Pasa del estado %s al estado READY",pcb_a_admitir->pid,estado_to_string(estado_anterior));

    }
    return NULL;
}

void* planificador_corto_plazo(void* arg) { 
    while (1) { 
        sem_wait(&sem_procesos_en_ready); // Espera que haya proceso en READY 
        sem_wait(&sem_cpus_libres); // Espera que haya una CPU libre 
        
        pthread_mutex_lock(&mutex_compactacion);
        while (compactacion_en_curso) {
            pthread_cond_wait(&cond_compactacion, &mutex_compactacion);
        }
        pthread_mutex_unlock(&mutex_compactacion);
 
        t_pcb* pcb = seleccionar_proceso();
        if (pcb == NULL) {
            sem_post(&sem_cpus_libres);
            continue;
        }
 
        t_cpu* cpu = obtener_cpu_libre();
        if (cpu == NULL) {
            agregar_a_ready(pcb);
            sem_post(&sem_cpus_libres);
            continue;
        }
        
        t_estado estado_anterior = pcb->estado; // Cambia estado 
        pcb->estado = EXEC; 
        pthread_mutex_lock(&cpu->mutex_estado);
        cpu->ocupado = true; 
        cpu->proceso_actual = pcb; 
        pthread_mutex_unlock(&cpu->mutex_estado);

        log_info(logger, "(%d) Pasa del estado %s al estado EXEC", pcb->pid, estado_to_string(estado_anterior)); // LOG OBLIGATORIO 
        
        despachar_proceso(pcb, cpu); // Manda el proceso a la CPU 
        
        bool usar_quantum = false;
        
        if (strcmp(algoritmo_planificacion, "RR") == 0) {
            usar_quantum = true;
        } else if (strcmp(algoritmo_planificacion, "CMN") == 0) {
            int prioridad = pcb->prioridad;
            if (prioridad < cantidad_colas &&
                strcmp(algoritmos_por_cola[prioridad], "RR") == 0) {
                usar_quantum = true;
            }
        }

        if (usar_quantum) {
            lanzar_timer_quantum(pcb, cpu);
        }

        cpu_release(cpu); // ya terminamos de usar el puntero acá; el timer (si se lanzó) tiene su propia referencia
    }
    return NULL;
} 


// ALGORITMOS DE PLANIFICACION
//FIFO, RR Y CMN.

t_pcb* seleccionar_proceso() {
    //CMN
    if (strcmp(algoritmo_planificacion, "CMN") == 0) {
        return seleccionar_proceso_cmn();
    }

    // FIFO y RR
    pthread_mutex_lock(&mutex_cola_ready);
    t_pcb* seleccionado = list_is_empty(cola_ready) ? NULL : list_remove(cola_ready, 0);
    pthread_mutex_unlock(&mutex_cola_ready);
    return seleccionado;
}

t_pcb* seleccionar_proceso_cmn() {
    pthread_mutex_lock(&mutex_cola_ready);

    t_pcb* seleccionado = NULL;
    for (int i = 0; i < cantidad_colas; i++) { // recorre prioridad
        if (!list_is_empty(colas_ready_multinivel[i])) {
            seleccionado = list_remove(colas_ready_multinivel[i], 0);
            break;
        }
    }

    pthread_mutex_unlock(&mutex_cola_ready);
    return seleccionado;
}

void agregar_a_ready(t_pcb* pcb) {
    if (strcmp(algoritmo_planificacion, "CMN") == 0) {
        int prioridad = pcb->prioridad;
        if (prioridad >= cantidad_colas) {
            log_error(logger, "Proceso %d tiene prioridad %d fuera de rango",
                      pcb->pid, prioridad);
            return;
        }
        pthread_mutex_lock(&mutex_cola_ready);
        list_add(colas_ready_multinivel[prioridad], pcb);
        pthread_mutex_unlock(&mutex_cola_ready);
        verificar_desalojo_por_prioridad(pcb);
    } else {
        pthread_mutex_lock(&mutex_cola_ready);
        list_add(cola_ready, pcb);
        pthread_mutex_unlock(&mutex_cola_ready);
        verificar_desalojo_por_prioridad(pcb);
    }
    sem_post(&sem_procesos_en_ready);
}

void verificar_desalojo_por_prioridad(t_pcb* pcb_nuevo) {
    if (!queue_preemption) return;
    if (strcmp(algoritmo_planificacion, "CMN") != 0) return;

    pthread_mutex_lock(&mutex_lista_cpus);
    for (int i = 0; i < list_size(lista_cpus); i++) {
        t_cpu* cpu = list_get(lista_cpus, i);

        pthread_mutex_lock(&cpu->mutex_estado);
        bool ocupada = cpu->ocupado && cpu->proceso_actual != NULL;
        t_pcb* ejecutando = ocupada ? cpu->proceso_actual : NULL;
        pthread_mutex_unlock(&cpu->mutex_estado);

        if (ocupada) {
            if (pcb_nuevo->prioridad < ejecutando->prioridad) {
                log_info(logger,
                    " (%d) Prioridad: %d - Desalojado por cola más prioritaria "
                    "por el proceso %d con prioridad %d",
                    ejecutando->pid, ejecutando->prioridad,
                    pcb_nuevo->pid, pcb_nuevo->prioridad);

                t_paquete* paquete = crear_paquete(INTERRUMPIR_PROCESO);
                paquete->buffer = crear_buffer(sizeof(uint32_t));
                anadir_a_buffer(paquete->buffer, &ejecutando->pid, sizeof(uint32_t));
                enviar_paquete(paquete, cpu->socket);
            }
        }
    }
    pthread_mutex_unlock(&mutex_lista_cpus);
}

t_cpu* obtener_cpu_libre() {
    pthread_mutex_lock(&mutex_lista_cpus);

    t_cpu* cpu_libre = NULL;
    for (int i = 0; i < list_size(lista_cpus); i++) {
        t_cpu* cpu = list_get(lista_cpus, i);
        pthread_mutex_lock(&cpu->mutex_estado);
        bool libre = !cpu->ocupado;
        pthread_mutex_unlock(&cpu->mutex_estado);
        if (libre) {
            cpu_libre = cpu;
            cpu_retain(cpu_libre); // el llamador usa este puntero fuera de este lock; hace cpu_release() cuando termina
            break;
        }
    }
    pthread_mutex_unlock(&mutex_lista_cpus);
    return cpu_libre;
}

void despachar_proceso(t_pcb* pcb, t_cpu* cpu) {
    // creamos el paquete con el código DESPACHAR_PROCESO
    t_paquete* paquete = crear_paquete(DESPACHAR_PROCESO);

    // Calculamos el tamaño: pid (4 bytes) + registros + path
    //uint32_t largo_path = strlen(pcb->path_instrucciones) + 1; // +1 por el '\0'
    paquete->buffer = crear_buffer(sizeof(uint32_t)); //PID
    anadir_a_buffer(paquete->buffer, &pcb->pid, sizeof(uint32_t));
    enviar_paquete(paquete, cpu->socket);
}

// Usar SOLO para syscalls que, según el enunciado, deben liberar la CPU
// y hacer que el proceso vuelva a competir por READY (todas menos
// MEM_ALLOC/MEM_FREE, que sí tienen la excepción de volver a la misma CPU).
void liberar_cpu_y_reencolar(t_pcb* pcb, t_cpu* cpu) {
    pthread_mutex_lock(&cpu->mutex_estado);
    cpu->ocupado = false;
    cpu->proceso_actual = NULL;
    pthread_mutex_unlock(&cpu->mutex_estado);
    sem_post(&sem_cpus_libres);

    pcb->estado = READY;
    log_info(logger, " (%d) Pasa del estado EXEC al estado READY", pcb->pid);
    agregar_a_ready(pcb);
}

void lanzar_timer_quantum(t_pcb* pcb, t_cpu* cpu) {
    pcb_retain(pcb); // idem timer_suspension: este hilo va a leer pcb->estado tras un usleep
    cpu_retain(cpu); // este hilo va a leer cpu->proceso_actual/socket tras un usleep

    t_args_timer* args = malloc(sizeof(t_args_timer));
    args->pcb = pcb;
    args->cpu = cpu;

    pthread_t hilo_timer;
    pthread_create(&hilo_timer, NULL, (void*)timer_quantum, args);
    pthread_detach(hilo_timer);
    // pthread_detach: el hilo se limpia solo cuando termina
    // no necesitamos esperar que termine con pthread_join
}

void* timer_quantum(void* arg) {
    t_args_timer* args = (t_args_timer*)arg;
    t_pcb* pcb = args->pcb;
    t_cpu* cpu = args->cpu;
    free(args); // liberamos la memoria del struct de argumentos

    // esperamos el tiempo del quantum
    // rr_quantum está en milisegundos, usleep espera microsegundos → × 1000
    usleep(rr_quantum * 1000);

    // Al despertar, verificamos si el proceso SIGUE en EXEC en esa CPU
    // puede que ya haya terminado o se haya bloqueado por IO antes de que expire el quantum
    pthread_mutex_lock(&cpu->mutex_estado);
    bool sigue_en_esta_cpu = (cpu->proceso_actual == pcb);
    pthread_mutex_unlock(&cpu->mutex_estado);

    if (sigue_en_esta_cpu && pcb->estado == EXEC) {
        log_info(logger, "(%d) - Desalojado por fin de quantum", pcb->pid);

        // Mandamos interrupción a la CPU para que devuelva el proceso
        t_paquete* paquete = crear_paquete(INTERRUMPIR_PROCESO);
        paquete->buffer = crear_buffer(sizeof(uint32_t));
        anadir_a_buffer(paquete->buffer, &pcb->pid, sizeof(uint32_t));
        enviar_paquete(paquete, cpu->socket);
    }

    pcb_release(pcb);
    cpu_release(cpu);
    return NULL;
}


char* estado_to_string(t_estado estado) {
    switch(estado) {
        case NEW:         return "NEW";
        case READY:       return "READY";
        case EXEC:        return "EXEC";
        case BLOCK:       return "BLOCK";
        case SUSP_READY:  return "SUSP_READY";
        case SUSP_BLOCK:  return "SUSP_BLOCK";
        case EXIT_ESTADO: return "EXIT";
        default:          return "DESCONOCIDO";
    }
}
//  MEDIANO PLAZO

void iniciar_timer_suspension(t_pcb* pcb) {
    pcb_retain(pcb); // el timer va a guardar este puntero y usarlo tras un usleep: se asegura de que siga vivo
    t_args_susp* args = malloc(sizeof(t_args_susp));
    args->pcb = pcb;
    pthread_t hilo;
    pthread_create(&hilo, NULL, timer_suspension, args);
    pthread_detach(hilo);
}

void* timer_suspension(void* arg) {
    t_args_susp* args = (t_args_susp*) arg;
    t_pcb* pcb = args->pcb;
    free(args);

    usleep(suspension_timeout * 1000);

    if (sistema_esta_finalizado()) {
        pcb_release(pcb);
        return NULL;
    }

    pthread_mutex_lock(&mutex_cola_block);
    if (pcb->estado != BLOCK) {
        // la IO ya terminó (o consiguió el mutex) antes de que venciera el timeout: no hacemos nada
        pthread_mutex_unlock(&mutex_cola_block);
        pcb_release(pcb);
        return NULL;
    }
    list_remove_element(cola_block, pcb);
    pcb->estado = SUSP_BLOCK;
    clock_gettime(CLOCK_MONOTONIC, &pcb->momento_suspension);
    pthread_mutex_unlock(&mutex_cola_block);

    log_info(logger, "(%d) Pasa del estado BLOCK al estado SUSP_BLOCK", pcb->pid);

    bool suspension_ok = solicitar_suspension_a_memoria(pcb); // KM mueve los segmentos del proceso a SWAP (bloqueante)

    if (!suspension_ok || sistema_esta_finalizado()) {
        pcb_release(pcb);
        return NULL;
    }

    pthread_mutex_lock(&mutex_cola_susp_block);
    list_add(cola_susp_block, pcb);
    pthread_mutex_unlock(&mutex_cola_susp_block);

    pcb_release(pcb);
    return NULL;
}

t_resultado_desbloqueo desbloquear_proceso(t_pcb* pcb) {
    pthread_mutex_lock(&mutex_cola_block);
    if (pcb->estado == BLOCK) {
        list_remove_element(cola_block, pcb);
        pcb->estado = READY;
        pthread_mutex_unlock(&mutex_cola_block);
        agregar_a_ready(pcb);
        return DESBLOQUEO_A_READY;
    }
    pthread_mutex_unlock(&mutex_cola_block);

    // ya estaba SUSP_BLOCK
    pthread_mutex_lock(&mutex_cola_susp_block);
    list_remove_element(cola_susp_block, pcb);
    pthread_mutex_unlock(&mutex_cola_susp_block);

    pcb->estado = SUSP_READY;

    pthread_mutex_lock(&mutex_cola_susp_ready);
    list_add(cola_susp_ready, pcb);
    pthread_mutex_unlock(&mutex_cola_susp_ready);

    sem_post(&sem_memoria_disponible); // por si ya hay lugar para des-suspenderlo de una
    return DESBLOQUEO_A_SUSP_READY;
}

void* planificador_mediano_plazo(void* arg) {
    while (1) {
        sem_wait(&sem_memoria_disponible);
        intentar_desuspender_procesos();
        intentar_despachar_mem_alloc();
    }
    return NULL;
}

bool comparar_por_prioridad_y_antiguedad(void* p1, void* p2) {
    t_pcb* a = (t_pcb*) p1;
    t_pcb* b = (t_pcb*) p2;
    if (a->prioridad != b->prioridad) return a->prioridad < b->prioridad;
    if (a->momento_suspension.tv_sec != b->momento_suspension.tv_sec)
        return a->momento_suspension.tv_sec < b->momento_suspension.tv_sec;
    return a->momento_suspension.tv_nsec < b->momento_suspension.tv_nsec;
}

bool sistema_esta_finalizado() {
    pthread_mutex_lock(&mutex_sistema_finalizado);
    bool finalizado = sistema_finalizado;
    pthread_mutex_unlock(&mutex_sistema_finalizado);
    return finalizado;
}

bool km_esta_desconectado() {
    pthread_mutex_lock(&mutex_sistema_finalizado);
    bool desconectado = km_desconectado;
    pthread_mutex_unlock(&mutex_sistema_finalizado);
    return desconectado;
}

void intentar_desuspender_procesos() {
    if (sistema_esta_finalizado()) return;

    pthread_mutex_lock(&mutex_cola_susp_ready);

    if (sistema_esta_finalizado()) {
        pthread_mutex_unlock(&mutex_cola_susp_ready);
        return;
    }

    list_sort(cola_susp_ready, (void*) comparar_por_prioridad_y_antiguedad);

    int i = 0;
    while (i < list_size(cola_susp_ready) && !sistema_esta_finalizado()) {
        t_pcb* pcb = list_get(cola_susp_ready, i);

        if (solicitar_desuspension_a_memoria(pcb)) {
            list_remove(cola_susp_ready, i);
            pcb->estado = READY;
            log_info(logger, "(%d) Pasa del estado SUSP_READY al estado READY", pcb->pid);
            agregar_a_ready(pcb);
        } else if (km_desconectado_en_desuspension) {
            break;
        } else {
            i++;
        }
    }

    pthread_mutex_unlock(&mutex_cola_susp_ready);

    if (km_desconectado_en_desuspension) {
        km_desconectado_en_desuspension = false;
        finalizar_por_desconexion_km();
    }
}

bool solicitar_suspension_a_memoria(t_pcb* pcb) {
    t_paquete* pedido = crear_paquete(SUSP_PROCESO);
    pedido->buffer = crear_buffer(sizeof(uint32_t));
    anadir_a_buffer(pedido->buffer, &pcb->pid, sizeof(uint32_t));

    pthread_mutex_lock(&mutex_socket_km);
    enviar_paquete(pedido, socket_kernel_memory);
    t_paquete* respuesta = recibir_paquete(socket_kernel_memory);
    pthread_mutex_unlock(&mutex_socket_km);

    if (respuesta == NULL) {
        log_error(logger, "KM se desconectó durante SUSP_PROCESO");
        finalizar_por_desconexion_km();
        return false;
    }
    bool ok = (respuesta->codigo_operacion == OK);
    liberar_paquete(respuesta); // faltaba: leak reportado por Valgrind
    return ok;
}

bool solicitar_desuspension_a_memoria(t_pcb* pcb) {
    t_paquete* pedido = crear_paquete(DESUSP_PROCESO);
    pedido->buffer = crear_buffer(sizeof(uint32_t));
    anadir_a_buffer(pedido->buffer, &pcb->pid, sizeof(uint32_t));

    pthread_mutex_lock(&mutex_socket_km);
    enviar_paquete(pedido, socket_kernel_memory);
    t_paquete* respuesta = recibir_paquete(socket_kernel_memory);
    pthread_mutex_unlock(&mutex_socket_km);

    if (respuesta == NULL) {
        log_error(logger, "Kernel Memory se desconectó durante DESUSP_PROCESO");
        km_desconectado_en_desuspension = true;
        return false;
    }
    bool ok = (respuesta->codigo_operacion == OK);
    liberar_paquete(respuesta); // faltaba: leak reportado por Valgrind
    return ok;
}

// Fin mediano plazo
// -----------------------------MUTEX ¡CON HERENCIA! :D-----------------------------------

void ejecutar_mutex_lock(t_pcb* pcb, t_cpu* cpu, char* nombre) {
    t_kernel_mutex* mutex = buscar_mutex(nombre);
    if (mutex == NULL) {
        log_error(logger, "Mutex %s no existe", nombre);
        liberar_cpu_y_reencolar(pcb, cpu);
        return;
    }

    if (!mutex->ocupado) {
        mutex->ocupado = true;
        mutex->owner_pid = pcb->pid;
        log_info(logger, " (%d) Toma el Mutex %s", pcb->pid, nombre); // LOG OBLIGATORIO
        // Consiguió el mutex sin bloquearse: igual libera la CPU y vuelve
        // a competir por READY, no se queda pegado a esta CPU.
        liberar_cpu_y_reencolar(pcb, cpu);
    } else {
        //  ocupado
        log_info(logger, " (%d) Pasa del estado EXEC al estado BLOCK", pcb->pid);
        pcb->estado = BLOCK;

        pthread_mutex_lock(&mutex_cola_block);
        list_add(cola_block, pcb);
        pthread_mutex_unlock(&mutex_cola_block);

        list_add(mutex->cola_bloqueados, pcb);

        uint32_t prioridad_max = pcb->prioridad; // el que acaba de bloquearse
        for (int i = 0; i < list_size(mutex->cola_bloqueados); i++) {
            t_pcb* bloqueado = list_get(mutex->cola_bloqueados, i);
            if (bloqueado->prioridad < prioridad_max) {
                prioridad_max = bloqueado->prioridad;
            }
        }

        t_pcb* owner = buscar_pcb_por_pid(mutex->owner_pid);
        if (owner != NULL && prioridad_max < owner->prioridad) {
            uint32_t prioridad_vieja = owner->prioridad;
            owner->prioridad         = prioridad_max;
            log_info(logger, "%d Cambio de prioridad: %d - %d",
                     owner->pid, prioridad_vieja, owner->prioridad);
        }

        pthread_mutex_lock(&cpu->mutex_estado);
        cpu->ocupado = false;
        cpu->proceso_actual = NULL;
        pthread_mutex_unlock(&cpu->mutex_estado);
        sem_post(&sem_cpus_libres);

        iniciar_timer_suspension(pcb);
    }
}

void ejecutar_mutex_unlock(t_pcb* pcb, char* nombre) {
    t_kernel_mutex* mutex = buscar_mutex(nombre);
    if (mutex == NULL) return;

    log_info(logger, " (%d) Libera el Mutex %s", pcb->pid, nombre); // LOG OBLIGATORIO

    // restauro prioridad original
     if (pcb->prioridad != pcb->prioridad_original) {
        uint32_t prioridad_vieja = pcb->prioridad;
        pcb->prioridad = pcb->prioridad_original;
        log_info(logger, "%d Cambio de prioridad: %d - %d",
                 pcb->pid, prioridad_vieja, pcb->prioridad);
    }

    if (!list_is_empty(mutex->cola_bloqueados)) {
        t_pcb* proximo = list_remove(mutex->cola_bloqueados, 0);
        mutex->owner_pid = proximo->pid;

        log_info(logger, "(%d) Toma el Mutex %s", proximo->pid, nombre);

        if (!list_is_empty(mutex->cola_bloqueados)) {
            uint32_t prioridad_max = proximo->prioridad_original;
            for (int i = 0; i < list_size(mutex->cola_bloqueados); i++) {
                t_pcb* bloqueado = list_get(mutex->cola_bloqueados, i);
                if (bloqueado->prioridad < prioridad_max) {
                    prioridad_max = bloqueado->prioridad;
                }
            }
            if (prioridad_max < proximo->prioridad) {
                uint32_t vieja       = proximo->prioridad;
                proximo->prioridad   = prioridad_max;
                log_info(logger, "%d Cambio de prioridad: %d - %d",
                         proximo->pid, vieja, proximo->prioridad);
            }
        }
 
        t_resultado_desbloqueo resultado = desbloquear_proceso(proximo);
        if (resultado == DESBLOQUEO_A_READY) {
            log_info(logger, "(%d) Pasa del estado BLOCK al estado READY", proximo->pid);
        } else {
            log_info(logger, "(%d) Pasa del estado SUSP_BLOCK al estado SUSP_READY", proximo->pid);
        }
    } else {
        mutex->ocupado   = false;
        mutex->owner_pid = -1;
    }
}

// funciones basicas de mutex para la herencia
void ejecutar_mutex_create(t_pcb* pcb, char* nombre) {
    t_kernel_mutex* existente = buscar_mutex(nombre);
    if (existente != NULL) {
        log_error(logger, "Mutex %s ya existe", nombre);
        return;
    }

    t_kernel_mutex* nuevo = malloc(sizeof(t_kernel_mutex)); // creo el mutex 
    nuevo->nombre          = string_duplicate(nombre);
    nuevo->ocupado         = false;
    nuevo->owner_pid       = -1;
    nuevo->cola_bloqueados = list_create();

    pthread_mutex_lock(&mutex_lista_mutex);
    list_add(lista_mutex, nuevo);
    pthread_mutex_unlock(&mutex_lista_mutex);

    log_debug(logger, "Mutex %s creado por proceso %d", nombre, pcb->pid); // log NO obligatorio 
}

t_kernel_mutex* buscar_mutex(char* nombre) {
    pthread_mutex_lock(&mutex_lista_mutex);

    t_kernel_mutex* encontrado = NULL;
    for (int i = 0; i < list_size(lista_mutex); i++) {
        t_kernel_mutex* m = list_get(lista_mutex, i);
        if (strcmp(m->nombre, nombre) == 0) {
            encontrado = m;
            break;
        }
    }

    pthread_mutex_unlock(&mutex_lista_mutex);
    return encontrado;
}

void liberar_mutexes_de_proceso(t_pcb* pcb) {
    pthread_mutex_lock(&mutex_lista_mutex);
 
    for (int i = 0; i < list_size(lista_mutex); i++) {
        t_kernel_mutex* mutex = list_get(lista_mutex, i);
        if (!mutex->ocupado || mutex->owner_pid != (int)pcb->pid) continue;
 
        log_info(logger, " (%d) Libera el Mutex %s", pcb->pid, mutex->nombre);
 
        // restaurar prioridad del proceso que finalizó
        if (pcb->prioridad != pcb->prioridad_original) {
            pcb->prioridad = pcb->prioridad_original;
        }
 
        if (!list_is_empty(mutex->cola_bloqueados)) {
            t_pcb* proximo   = list_remove(mutex->cola_bloqueados, 0);
            mutex->owner_pid = proximo->pid;
 
            log_info(logger, " (%d) Toma el Mutex %s", proximo->pid, mutex->nombre);
 
            pthread_mutex_unlock(&mutex_lista_mutex); // soltamos antes de tomar otros locks
 
             t_resultado_desbloqueo resultado = desbloquear_proceso(proximo);
            if (resultado == DESBLOQUEO_A_READY) {
                log_info(logger, "(%d) Pasa del estado BLOCK al estado READY", proximo->pid);
            } else {
                log_info(logger, "(%d) Pasa del estado SUSP_BLOCK al estado SUSP_READY", proximo->pid);
            }

 
            pthread_mutex_lock(&mutex_lista_mutex); // retomamos para seguir iterando
        } else {
            mutex->ocupado   = false;
            mutex->owner_pid = -1;
        }
    }
 
    pthread_mutex_unlock(&mutex_lista_mutex);
}

void destruir_mutex(void* elemento) {
    t_kernel_mutex* mutex = (t_kernel_mutex*)elemento;
    free(mutex->nombre);
    list_destroy(mutex->cola_bloqueados);
    free(mutex);
}


// ---------------------------------------------------------------------
// FIX: buscar_pcb_por_pid no buscaba en colas_ready_multinivel.
// Por eso, cuando el owner de un mutex estaba en READY dentro de una
// cola de prioridad (y no en la cola_ready simple), la función devolvía
// NULL y el log "Cambio de prioridad" nunca se imprimía.
//
// Reemplazá tu función buscar_pcb_por_pid en kernel_scheduler/src/main.c
// por esta versión completa.
// ---------------------------------------------------------------------

t_pcb* buscar_pcb_por_pid(uint32_t pid) {
    pthread_mutex_lock(&mutex_cola_ready);
    for (int i = 0; i < list_size(cola_ready); i++) {
        t_pcb* pcb = list_get(cola_ready, i);
        if (pcb->pid == pid) {
            pthread_mutex_unlock(&mutex_cola_ready);
            return pcb;
        }
    }
    // FIX: también hay que buscar en las colas multinivel (READY por prioridad)
    for (int i = 0; i < cantidad_colas; i++) {
        for (int j = 0; j < list_size(colas_ready_multinivel[i]); j++) {
            t_pcb* pcb = list_get(colas_ready_multinivel[i], j);
            if (pcb->pid == pid) {
                pthread_mutex_unlock(&mutex_cola_ready);
                return pcb;
            }
        }
    }
    pthread_mutex_unlock(&mutex_cola_ready);

    pthread_mutex_lock(&mutex_cola_block);
    for (int i = 0; i < list_size(cola_block); i++) {
        t_pcb* pcb = list_get(cola_block, i);
        if (pcb->pid == pid) {
            pthread_mutex_unlock(&mutex_cola_block);
            return pcb;
        }
    }
    pthread_mutex_unlock(&mutex_cola_block);

    pthread_mutex_lock(&mutex_lista_cpus);
    for (int i = 0; i < list_size(lista_cpus); i++) {
        t_cpu* cpu = list_get(lista_cpus, i);
        if (cpu->proceso_actual != NULL && cpu->proceso_actual->pid == pid) {
            t_pcb* pcb = cpu->proceso_actual;
            pthread_mutex_unlock(&mutex_lista_cpus);
            return pcb;
        }
    }
    pthread_mutex_unlock(&mutex_lista_cpus);

    pthread_mutex_lock(&mutex_cola_susp_ready);
    for (int i = 0; i < list_size(cola_susp_ready); i++) {
        t_pcb* pcb = list_get(cola_susp_ready, i);
        if (pcb->pid == pid) {
            pthread_mutex_unlock(&mutex_cola_susp_ready);
            return pcb;
        }
    }
    pthread_mutex_unlock(&mutex_cola_susp_ready);

    pthread_mutex_lock(&mutex_cola_susp_block);
    for (int i = 0; i < list_size(cola_susp_block); i++) {
        t_pcb* pcb = list_get(cola_susp_block, i);
        if (pcb->pid == pid) {
            pthread_mutex_unlock(&mutex_cola_susp_block);
            return pcb;
        }
    }
    pthread_mutex_unlock(&mutex_cola_susp_block);

    return NULL;
}
// ----------------------------- MUTEX -CON HERENCIA :D- ----------------------------------


// ------------------------------- BSOD -----------------------------
void* escuchar_kernel_memory(void* arg) {
    while (1) {
        // espera mensajes del Kernel Memory y se bloquea acá hasta que llegue algo
        t_paquete* paquete = recibir_paquete(socket_kernel_memory_notif);

        if (paquete == NULL) {
            // socket cerró -> Kernel Memory se cayó/se cerró (ej. Ctrl+C).
            // Esto NO es un BSOD: el enunciado reserva ese motivo específicamente
            // para cuando KM notifica MEM_CORRUPT (por desconexión de un Memory
            // Stick). Acá simplemente perdimos la conexión con KM.
            log_error(logger, "Kernel Memory desconectado inesperadamente");
            pthread_mutex_lock(&mutex_sistema_finalizado);
            km_desconectado = true;
            pthread_mutex_unlock(&mutex_sistema_finalizado);
            finalizar_por_desconexion_km();
            break;
        }

        switch (paquete->codigo_operacion) {
            case MEM_CORRUPT:
                // el Kernel Memory detectó corrupción (Memory Stick desconectado)
                ejecutar_BSOD();
                break;

            case MEMORIA_DISPONIBLE: 
                log_info(logger, "Kernel Memory notificó más memoria disponible, se reintenta des-suspender procesos");
                sem_post(&sem_memoria_disponible);
                break;

            case DESUSP_PROCESO: {
                pthread_mutex_lock(&mutex_cola_susp_block);
                list_sort(cola_susp_block, (void*)comparar_prioridad);
                uint32_t cantidad = list_size(cola_susp_block);

                 t_paquete* respuesta = crear_paquete(DESUSP_PROCESO);
                 respuesta->buffer = crear_buffer(
                    sizeof(uint32_t) +               
                    sizeof(uint32_t) * cantidad    
                );

                anadir_a_buffer(respuesta->buffer, &cantidad, sizeof(uint32_t));

                for (int i = 0; i < cantidad; i++) {
                t_pcb* pcb = list_get(cola_susp_block, i);
                anadir_a_buffer(respuesta->buffer, &pcb->pid, sizeof(uint32_t));
                }

                pthread_mutex_unlock(&mutex_cola_susp_block);

                pthread_mutex_lock(&mutex_socket_km);
                enviar_paquete(respuesta, socket_kernel_memory);
                pthread_mutex_unlock(&mutex_socket_km);
                break;
            }
            case OK:{
                uint32_t cantidad;
                leer_buffer(paquete->buffer, &cantidad, sizeof(uint32_t));

                for (int i = 0; i < cantidad; i++) {
                    uint32_t pid;
                    leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));

                    pthread_mutex_lock(&mutex_cola_susp_block);
                    t_pcb* pcb = NULL;
                    for (int j = 0; j < list_size(cola_susp_block); j++) {
                        t_pcb* p = list_get(cola_susp_block, j);
                        if (p->pid == pid) {
                            pcb = list_remove(cola_susp_block, j);
                            break;
                        }
                    }
                    pthread_mutex_unlock(&mutex_cola_susp_block);

                    if (pcb != NULL) {
                        pcb->estado = READY;
                        log_info(logger, "(%d) Pasa del estado SUSP_BLOCK al estado READY",pcb->pid);
                        agregar_a_ready(pcb);
                    }
                }
                break;
            }
            default:
                log_error(logger, "Mensaje desconocido del Kernel Memory");
                break;
        }

        liberar_paquete(paquete);
    }
    return NULL;
}

bool comparar_prioridad(void* a, void* b) {
    t_pcb* pcb_a = (t_pcb*)a;
    t_pcb* pcb_b = (t_pcb*)b;
    return pcb_a->prioridad < pcb_b->prioridad;
}

void gestionar_compactacion(t_cpu* cpu_solicitante) {
    pthread_mutex_lock(&mutex_compactacion);
    compactacion_en_curso = true;
    pthread_mutex_unlock(&mutex_compactacion);

    pthread_mutex_lock(&mutex_desalojo_confirmado);
    cpus_desalojadas_confirmadas = 0;
    cpus_ocupadas_al_compactar   = 0;
    pthread_mutex_unlock(&mutex_desalojo_confirmado);

    pthread_mutex_lock(&mutex_lista_cpus);
    for (int i = 0; i < list_size(lista_cpus); i++) {
        t_cpu* cpu = list_get(lista_cpus, i);
        if (cpu == cpu_solicitante) continue;

        pthread_mutex_lock(&cpu->mutex_estado);
        bool ocupada = cpu->ocupado && cpu->proceso_actual != NULL;
        uint32_t pid_actual = ocupada ? cpu->proceso_actual->pid : 0;
        pthread_mutex_unlock(&cpu->mutex_estado);

        if (ocupada) {
            pthread_mutex_lock(&mutex_desalojo_confirmado);
            cpus_ocupadas_al_compactar++;
            pthread_mutex_unlock(&mutex_desalojo_confirmado);

            t_paquete* paquete = crear_paquete(INTERRUMPIR_PROCESO);
            paquete->buffer = crear_buffer(sizeof(uint32_t));
            anadir_a_buffer(paquete->buffer, &pid_actual, sizeof(uint32_t));
            enviar_paquete(paquete, cpu->socket);
        }
    }
    pthread_mutex_unlock(&mutex_lista_cpus);

    pthread_mutex_lock(&mutex_desalojo_confirmado);
    while (cpus_desalojadas_confirmadas < cpus_ocupadas_al_compactar) {
        pthread_cond_wait(&cond_desalojo_confirmado, &mutex_desalojo_confirmado);
    }
    pthread_mutex_unlock(&mutex_desalojo_confirmado);

    pthread_mutex_lock(&mutex_socket_km);
    t_paquete* disparo_compactacion = crear_paquete(COMPACTAR);
    disparo_compactacion->buffer = crear_buffer(0);
    enviar_paquete(disparo_compactacion, socket_kernel_memory);

    t_paquete* fin = recibir_paquete(socket_kernel_memory);
    pthread_mutex_unlock(&mutex_socket_km);

    if (fin == NULL) {
        log_error(logger, "KM se desconectó durante la compactación");
        // liberamos a quienes estén esperando cond_compactacion para que no
        // queden colgados, pero SIN marcar la compactación como terminada
        // con éxito, ya que en verdad no sabemos si se completó.
        pthread_mutex_lock(&mutex_compactacion);
        compactacion_en_curso = false;
        pthread_cond_broadcast(&cond_compactacion);
        pthread_mutex_unlock(&mutex_compactacion);
        finalizar_por_desconexion_km();
        return;
    }
    liberar_paquete(fin);

    log_info(logger, "Fin de compactación");

    pthread_mutex_lock(&mutex_compactacion);
    compactacion_en_curso = false;
    pthread_cond_broadcast(&cond_compactacion);
    pthread_mutex_unlock(&mutex_compactacion);

    sem_post(&sem_memoria_disponible);
}

void ejecutar_BSOD(){
    pthread_mutex_lock(&mutex_sistema_finalizado);
    if (sistema_finalizado) {
        pthread_mutex_unlock(&mutex_sistema_finalizado);
        return;
    }
    sistema_finalizado = true;
    pthread_mutex_unlock(&mutex_sistema_finalizado);

    motivo_finalizacion_sistema = "BSOD";

    log_error(logger," BSOD - Finalizando todos los procesos");
    finalizar_procesos();

    desconectar_cpus();

    log_error(logger," Kernel Scheduler finalizado por BSOD");
    exit(EXIT_FAILURE);
}

void finalizar_por_desconexion_km(){
    pthread_mutex_lock(&mutex_sistema_finalizado);
    if (sistema_finalizado) {
        pthread_mutex_unlock(&mutex_sistema_finalizado);
        return;
    }
    sistema_finalizado = true;
    km_desconectado = true;
    pthread_mutex_unlock(&mutex_sistema_finalizado);

    motivo_finalizacion_sistema = "KM_DESCONECTADO";

    log_error(logger," Se perdió la conexión con Kernel Memory - Finalizando todos los procesos");
    finalizar_procesos();

    desconectar_cpus();

    log_error(logger," Kernel Scheduler finalizado por desconexión de Kernel Memory");
    exit(EXIT_FAILURE);
}

void destruir_pcb(void* elemento) {
    pcb_release((t_pcb*)elemento);
}


void pcb_retain(t_pcb* pcb) {
    pthread_mutex_lock(&pcb->mutex_refs);
    pcb->refs++;
    pthread_mutex_unlock(&pcb->mutex_refs);
}


void pcb_release(t_pcb* pcb) {
    pthread_mutex_lock(&pcb->mutex_refs);
    pcb->refs--;
    int refs_restantes = pcb->refs;
    pthread_mutex_unlock(&pcb->mutex_refs);

    if (refs_restantes == 0) {
        pthread_mutex_destroy(&pcb->mutex_refs);
        free(pcb->path_instrucciones);
        free(pcb);
    }
}

void finalizar_pcb_bsod(void* elemento) {
        t_pcb* pcb = (t_pcb*)elemento;
        log_info(logger, "(%d) finalizó su ejecución con motivo de %s", pcb->pid, motivo_finalizacion_sistema);
        notificar_fin_proceso_a_km(pcb->pid); 
        pcb_release(pcb); // antes hacía free() directo, salteando el refcount
    }

void finalizar_procesos() {
    pthread_mutex_lock(&mutex_cola_new);
    pthread_mutex_lock(&mutex_cola_ready);
    pthread_mutex_lock(&mutex_cola_block);
    pthread_mutex_lock(&mutex_cola_susp_ready); 
    pthread_mutex_lock(&mutex_cola_susp_block);

    list_destroy_and_destroy_elements(cola_new,   finalizar_pcb_bsod);
    list_destroy_and_destroy_elements(cola_ready, finalizar_pcb_bsod);
    
    if (strcmp(algoritmo_planificacion, "CMN") == 0) {
        for (int i = 0; i < cantidad_colas; i++) {
            list_destroy_and_destroy_elements(colas_ready_multinivel[i], finalizar_pcb_bsod);
        }
    }

    list_destroy_and_destroy_elements(cola_block, finalizar_pcb_bsod);
    list_destroy_and_destroy_elements(cola_susp_ready, finalizar_pcb_bsod);
    list_destroy_and_destroy_elements(cola_susp_block, finalizar_pcb_bsod);

    pthread_mutex_unlock(&mutex_cola_susp_block); 
    pthread_mutex_unlock(&mutex_cola_susp_ready);
    pthread_mutex_unlock(&mutex_cola_new);
    pthread_mutex_unlock(&mutex_cola_ready);
    pthread_mutex_unlock(&mutex_cola_block);

    pthread_mutex_lock(&mutex_cola_mem_alloc_pendientes);
    int j = 0;
    while (j < list_size(cola_mem_alloc_pendientes)) {
    t_pedido_mem_alloc* p = list_remove(cola_mem_alloc_pendientes, j);
    finalizar_pcb_bsod(p->pcb);
    free(p);
    }
    pthread_mutex_unlock(&mutex_cola_mem_alloc_pendientes);
}

void desconectar_cpus(void){
    pthread_mutex_lock(&mutex_lista_cpus);

    for(int i = 0; i < list_size(lista_cpus); i++){
        t_cpu* cpu = list_get(lista_cpus, i);

        pthread_mutex_lock(&cpu->mutex_estado);
        bool ocupada = cpu->ocupado && cpu->proceso_actual != NULL;
        t_pcb* pcb_en_curso = ocupada ? cpu->proceso_actual : NULL;
        cpu->proceso_actual = NULL;
        cpu->ocupado = false;
        pthread_mutex_unlock(&cpu->mutex_estado);

        if (ocupada) {
            t_paquete* paquete = crear_paquete(INTERRUMPIR_PROCESO);
            paquete->buffer = crear_buffer(sizeof(uint32_t));
            anadir_a_buffer(paquete->buffer, &pcb_en_curso->pid, sizeof(uint32_t));
            enviar_paquete(paquete, cpu->socket);

            finalizar_pcb_bsod(pcb_en_curso);
        }
        close(cpu->socket);
        cpu_release(cpu);
    }

    list_destroy(lista_cpus);
    pthread_mutex_unlock(&mutex_lista_cpus);
}

// ------------------------------- FIN - BSOD -----------------------------

// ------------------------------- GESTION IO (BLOCK) ----------------------------
//
// IMPORTANTE: cuando todas las IOs de un tipo están ocupadas, el pedido NO
// se pierde. Se encola en cola_sleep_pendientes / cola_stdin_pendientes /
// cola_stdout_pendientes y se reintenta despachar cada vez que una IO de
// ese tipo se libera (fin de IO) o se conecta una nueva. Antes, el pedido
// se descartaba con un log_error y el proceso se quedaba bloqueado para
// siempre (nunca más volvía a READY ni finalizaba).
void gestionar_io_sleep(t_pcb* pcb, t_cpu* cpu, uint32_t tiempo_ms) {
    pcb->estado = BLOCK;
    log_info(logger, " (%d) Pasa del estado EXEC al estado BLOCK", pcb->pid);

    pthread_mutex_lock(&mutex_cola_block);
    list_add(cola_block, pcb);
    pthread_mutex_unlock(&mutex_cola_block);

    // free CPU para otro proceso
    pthread_mutex_lock(&cpu->mutex_estado);
    cpu->ocupado = false;
    cpu->proceso_actual = NULL;
    pthread_mutex_unlock(&cpu->mutex_estado);
    sem_post(&sem_cpus_libres);

    t_pedido_sleep* pedido = malloc(sizeof(t_pedido_sleep));
    pedido->pcb = pcb;
    pedido->tiempo_ms = tiempo_ms;

    pthread_mutex_lock(&mutex_cola_sleep_pendientes);
    list_add(cola_sleep_pendientes, pedido);
    pthread_mutex_unlock(&mutex_cola_sleep_pendientes);

    iniciar_timer_suspension(pcb);
    intentar_despachar_sleep();
}

void intentar_despachar_io(t_tipo_io tipo) {
    switch (tipo) {
        case IO_SLEEP:  intentar_despachar_sleep();  break;
        case IO_STDIN:  intentar_despachar_stdin();  break;
        case IO_STDOUT: intentar_despachar_stdout(); break;
    }
}

// Mientras haya IOs de tipo SLEEP libres y pedidos pendientes, los empareja.
void intentar_despachar_sleep(void) {
    while (1) {
        t_io* io = buscar_io_libre(IO_SLEEP); // ya la marca ocupada si la encuentra

        pthread_mutex_lock(&mutex_cola_sleep_pendientes);
        t_pedido_sleep* pedido = list_is_empty(cola_sleep_pendientes)
            ? NULL : list_remove(cola_sleep_pendientes, 0);
        pthread_mutex_unlock(&mutex_cola_sleep_pendientes);

        if (io == NULL) {
            // no hay IO libre: si había un pedido lo dejamos como estaba
            if (pedido != NULL) {
                pthread_mutex_lock(&mutex_cola_sleep_pendientes);
                list_add_in_index(cola_sleep_pendientes, 0, pedido);
                pthread_mutex_unlock(&mutex_cola_sleep_pendientes);
            }
            return;
        }

        if (pedido == NULL) {
            // no había nadie esperando: liberamos la IO que habíamos reservado
            pthread_mutex_lock(&mutex_lista_ios);
            io->ocupada = false;
            pthread_mutex_unlock(&mutex_lista_ios);
            return;
        }

        t_paquete* paquete = crear_paquete(IO_EJECUTAR);
        paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
        anadir_a_buffer(paquete->buffer, &pedido->pcb->pid, sizeof(uint32_t));
        anadir_a_buffer(paquete->buffer, &pedido->tiempo_ms, sizeof(uint32_t));
        enviar_paquete(paquete, io->socket);

        t_args_io* args = malloc(sizeof(t_args_io));
        args->pcb = pedido->pcb;
        args->io  = io;
        pthread_t hilo_espera;
        pthread_create(&hilo_espera, NULL, (void*)esperar_fin_io, args);
        pthread_detach(hilo_espera);

        free(pedido);
        // seguimos el while por si hay más IOs libres y más pedidos encolados
    }
}

t_io* buscar_io_libre(t_tipo_io tipo) {
    pthread_mutex_lock(&mutex_lista_ios);

    t_io* encontrada = NULL;
    for(int i = 0; i < list_size(lista_ios); i++) {
        t_io* io = list_get(lista_ios, i);
        if(io->tipo == tipo && !io->ocupada) {
            io->ocupada = true;
            encontrada = io;
            break;
        }
    }
    pthread_mutex_unlock(&mutex_lista_ios);
    return encontrada;
}

void* esperar_fin_io(void* arg) {
    t_args_io* args = (t_args_io*)arg;
    t_pcb* pcb = args->pcb;
    t_io* io   = args->io;
    free(args);

    // espero q IO diga que terminó
    sem_wait(&io->sem_respuesta);
    t_paquete* respuesta = io->respuesta_pendiente;
    io->respuesta_pendiente = NULL;
    if (respuesta == NULL) {
        log_error(logger, "(%d) La IO se desconectó mientras se esperaba el fin de la IO", pcb->pid);
    } else {
        liberar_paquete(respuesta);
    }

    t_resultado_desbloqueo resultado = desbloquear_proceso(pcb);
    if (resultado == DESBLOQUEO_A_READY) {
        log_info(logger, " (%d) finalizó IO y pasa a READY", pcb->pid); // LOG OBLIGATORIO
    } else {
        log_info(logger, " (%d) finalizó IO y pasa a SUSP. READY", pcb->pid); // LOG OBLIGATORIO
    }

    pthread_mutex_lock(&mutex_lista_ios);
    io->ocupada = false;
    pthread_mutex_unlock(&mutex_lista_ios);
    intentar_despachar_io(io->tipo); // por si había otro pedido esperando esta IO

    return NULL;


}

void gestionar_io_stdin(t_pcb* pcb, t_cpu* cpu, uint32_t direccion, uint32_t tamano) {
    pcb->estado = BLOCK;
    log_info(logger, " (%d) Pasa del estado EXEC al estado BLOCK", pcb->pid);

    pthread_mutex_lock(&mutex_cola_block);
    list_add(cola_block, pcb);
    pthread_mutex_unlock(&mutex_cola_block);

    pthread_mutex_lock(&cpu->mutex_estado);
    cpu->ocupado = false;
    cpu->proceso_actual = NULL;
    pthread_mutex_unlock(&cpu->mutex_estado);
    sem_post(&sem_cpus_libres);

    t_pedido_stdin* pedido = malloc(sizeof(t_pedido_stdin));
    pedido->pcb = pcb;
    pedido->direccion = direccion;
    pedido->tamano = tamano;

    pthread_mutex_lock(&mutex_cola_stdin_pendientes);
    list_add(cola_stdin_pendientes, pedido);
    pthread_mutex_unlock(&mutex_cola_stdin_pendientes);

    iniciar_timer_suspension(pcb);
    intentar_despachar_stdin();
}

// Mientras haya IOs de tipo STDIN libres y pedidos pendientes, los empareja.
void intentar_despachar_stdin(void) {
    while (1) {
        t_io* io = buscar_io_libre(IO_STDIN);

        pthread_mutex_lock(&mutex_cola_stdin_pendientes);
        t_pedido_stdin* pedido = list_is_empty(cola_stdin_pendientes)
            ? NULL : list_remove(cola_stdin_pendientes, 0);
        pthread_mutex_unlock(&mutex_cola_stdin_pendientes);

        if (io == NULL) {
            if (pedido != NULL) {
                pthread_mutex_lock(&mutex_cola_stdin_pendientes);
                list_add_in_index(cola_stdin_pendientes, 0, pedido);
                pthread_mutex_unlock(&mutex_cola_stdin_pendientes);
            }
            return;
        }

        if (pedido == NULL) {
            pthread_mutex_lock(&mutex_lista_ios);
            io->ocupada = false;
            pthread_mutex_unlock(&mutex_lista_ios);
            return;
        }

        // mandamos a la IO: PID + tamaño a leer
        t_paquete* paquete = crear_paquete(IO_EJECUTAR);
        paquete->buffer = crear_buffer(sizeof(uint32_t) + sizeof(uint32_t));
        anadir_a_buffer(paquete->buffer, &pedido->pcb->pid, sizeof(uint32_t));
        anadir_a_buffer(paquete->buffer, &pedido->tamano, sizeof(uint32_t));
        enviar_paquete(paquete, io->socket);

        t_args_io* args = malloc(sizeof(t_args_io));
        args->pcb = pedido->pcb;
        args->io = io;
        args->direccion = pedido->direccion;
        args->tamano = pedido->tamano;
        pthread_t hilo_espera;
        pthread_create(&hilo_espera, NULL, (void*)esperar_fin_io_stdin, args);
        pthread_detach(hilo_espera);

        free(pedido);
    }
}

// rta STDIN ': trae datos que hay que mandar a Kernel Memory
void* esperar_fin_io_stdin(void* arg) {
    t_args_io* args = (t_args_io*)arg;
    t_pcb* pcb = args->pcb;
    t_io*  io  = args->io;
    uint32_t dir = args->direccion; //fisica
    uint32_t tam = args->tamano;
    free(args);

    sem_wait(&io->sem_respuesta);
    t_paquete* respuesta_io = io->respuesta_pendiente;
    io->respuesta_pendiente = NULL;

    if (respuesta_io == NULL) {
        log_error(logger, "(%d) La IO STDIN se desconectó antes de responder", pcb->pid);
        pthread_mutex_lock(&mutex_lista_ios);
        io->ocupada = false;
        pthread_mutex_unlock(&mutex_lista_ios);
        intentar_despachar_stdin();
        return NULL;
    }

    uint32_t pid;
    char* contenido = malloc(tam);
    leer_buffer(respuesta_io->buffer, &pid,      sizeof(uint32_t));
    leer_buffer(respuesta_io->buffer, contenido, tam);
    liberar_paquete(respuesta_io);

    // se pasa a  KM: PID + dirección física + tamaño + contenido
    t_paquete* escritura = crear_paquete(STDIN);
    escritura->buffer = crear_buffer(sizeof(uint32_t)*3 + tam);
    anadir_a_buffer(escritura->buffer, &pid, sizeof(uint32_t));
    anadir_a_buffer(escritura->buffer, &dir, sizeof(uint32_t));
    anadir_a_buffer(escritura->buffer, &tam, sizeof(uint32_t));
    anadir_a_buffer(escritura->buffer, contenido, tam);
    
    pthread_mutex_lock(&mutex_socket_km);
    enviar_paquete(escritura, socket_kernel_memory);
    t_paquete* ok = recibir_paquete(socket_kernel_memory); 
    pthread_mutex_unlock(&mutex_socket_km);
    free(contenido);

    if (ok == NULL) {
        log_error(logger, "KM se desconectó durante escritura de STDIN");
        finalizar_por_desconexion_km();
        return NULL;
    }
    liberar_paquete(ok);

    t_resultado_desbloqueo resultado = desbloquear_proceso(pcb);
    if (resultado == DESBLOQUEO_A_READY) {
        log_info(logger, " (%d) finalizó IO y pasa a READY", pcb->pid);
    } else {
        log_info(logger, " (%d) finalizó IO y pasa a SUSP. READY", pcb->pid);
    }

    pthread_mutex_lock(&mutex_lista_ios);
    io->ocupada = false;
    pthread_mutex_unlock(&mutex_lista_ios);
    intentar_despachar_stdin();

    return NULL;

}

// La lectura de los bytes a Kernel Memory NO depende de si hay una IO
// STDOUT libre (esa parte siempre se puede hacer), así que se sigue
// haciendo apenas llega la syscall. Lo único que se encola es el envío
// a la IO STDOUT en sí, para no perder el pedido si están todas ocupadas.
void gestionar_io_stdout(t_pcb* pcb, t_cpu* cpu, uint32_t direccion, uint32_t tamanio) {
    pcb->estado = BLOCK;
    log_info(logger, "(%d) Pasa del estado EXEC al estado BLOCK", pcb->pid);

    pthread_mutex_lock(&mutex_cola_block);
    list_add(cola_block, pcb);
    pthread_mutex_unlock(&mutex_cola_block);

    pthread_mutex_lock(&cpu->mutex_estado);
    cpu->ocupado = false; //libero 
    cpu->proceso_actual = NULL;
    pthread_mutex_unlock(&cpu->mutex_estado);
    sem_post(&sem_cpus_libres);

    pthread_mutex_lock(&mutex_socket_km);
    t_paquete* pedido_km = crear_paquete(STDOUT); // pido bytes a KM
    pedido_km->buffer = crear_buffer(sizeof(uint32_t) * 3);
    anadir_a_buffer(pedido_km->buffer, &pcb->pid,  sizeof(uint32_t));
    anadir_a_buffer(pedido_km->buffer, &direccion, sizeof(uint32_t));
    anadir_a_buffer(pedido_km->buffer, &tamanio,    sizeof(uint32_t));
    enviar_paquete(pedido_km, socket_kernel_memory);

    t_paquete* respuesta_km = recibir_paquete(socket_kernel_memory);
    pthread_mutex_unlock(&mutex_socket_km);

    if (respuesta_km == NULL) {
        log_error(logger, "KM se desconectó durante lectura de STDOUT");
        finalizar_por_desconexion_km();
        return;
    }

    void* contenido = malloc(tamanio);
    if(!respuesta_km->buffer){
        log_error(logger, "El buffer del paquete enviado por el Kernel Memory para STDOUT llegó vació");
        free(contenido);
        liberar_paquete(respuesta_km);
        return;
    }
    memcpy(contenido, respuesta_km->buffer->stream, tamanio); // ESTA ES LA LINEA 1994
    liberar_paquete(respuesta_km);

    t_pedido_stdout* pedido = malloc(sizeof(t_pedido_stdout));
    pedido->pcb = pcb;
    pedido->tamanio = tamanio;
    pedido->contenido = contenido;

    pthread_mutex_lock(&mutex_cola_stdout_pendientes);
    list_add(cola_stdout_pendientes, pedido);
    pthread_mutex_unlock(&mutex_cola_stdout_pendientes);

    iniciar_timer_suspension(pcb);
    intentar_despachar_stdout();
}

// Mientras haya IOs de tipo STDOUT libres y pedidos pendientes, los empareja.
void intentar_despachar_stdout(void) {
    while (1) {
        t_io* io = buscar_io_libre(IO_STDOUT);

        pthread_mutex_lock(&mutex_cola_stdout_pendientes);
        t_pedido_stdout* pedido = list_is_empty(cola_stdout_pendientes)
            ? NULL : list_remove(cola_stdout_pendientes, 0);
        pthread_mutex_unlock(&mutex_cola_stdout_pendientes);

        if (io == NULL) {
            if (pedido != NULL) {
                pthread_mutex_lock(&mutex_cola_stdout_pendientes);
                list_add_in_index(cola_stdout_pendientes, 0, pedido);
                pthread_mutex_unlock(&mutex_cola_stdout_pendientes);
            }
            return;
        }

        if (pedido == NULL) {
            pthread_mutex_lock(&mutex_lista_ios);
            io->ocupada = false;
            pthread_mutex_unlock(&mutex_lista_ios);
            return;
        }

        t_paquete* paquete_io = crear_paquete(IO_EJECUTAR);
        paquete_io->buffer    = crear_buffer(sizeof(uint32_t) * 2 + pedido->tamanio);
        anadir_a_buffer(paquete_io->buffer, &pedido->pcb->pid, sizeof(uint32_t));
        anadir_a_buffer(paquete_io->buffer, &pedido->tamanio, sizeof(uint32_t));
        anadir_a_buffer(paquete_io->buffer, pedido->contenido, pedido->tamanio);
        enviar_paquete(paquete_io, io->socket);

        t_args_io* args = malloc(sizeof(t_args_io));
        args->pcb = pedido->pcb;
        args->io  = io;
        pthread_t hilo_espera; // esperar a que IO avise que terminó
        pthread_create(&hilo_espera, NULL, (void*)esperar_fin_io, args);
        pthread_detach(hilo_espera);

        free(pedido->contenido);
        free(pedido);
    }
}

void handshake(int socket) {
    t_paquete* paquete = crear_paquete(KERNEL_SCHEDULER_HANDSHAKE);
    uint8_t es_notif = 0;

    paquete->buffer = crear_buffer(sizeof(uint8_t));
    anadir_a_buffer(paquete->buffer, &es_notif, sizeof(uint8_t));
    enviar_paquete(paquete, socket);

    log_info(logger, "Conectado a Kernel Memory.");
}

void handshake_notif(int socket) {
    t_paquete* paquete = crear_paquete(KERNEL_SCHEDULER_HANDSHAKE);

    uint8_t es_notif = 1;
    paquete->buffer = crear_buffer(sizeof(uint8_t) );

    anadir_a_buffer(paquete->buffer, &es_notif, sizeof(uint8_t));
    enviar_paquete(paquete, socket);

    log_debug(logger, "Canal de notificaciones con Kernel Memory establecido.");
}

void notificar_fin_proceso_a_km(uint32_t pid) {
    if (km_esta_desconectado()) return;
    t_paquete* paquete = crear_paquete(FINALIZAR_PROCESO);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &pid, sizeof(uint32_t));

    pthread_mutex_lock(&mutex_socket_km);
    enviar_paquete(paquete, socket_kernel_memory);
    pthread_mutex_unlock(&mutex_socket_km);

    sem_post(&sem_memoria_disponible);
}