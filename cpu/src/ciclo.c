#include "ciclo.h"

char* fetch(uint32_t pid, uint32_t pc) {
    log_info(logger, "PID: %u - FETCH - Program Counter: %u", pid, pc);

    //Se crea paquete para pedir instrucción al Kernel Memory
    t_paquete* paquete = crear_paquete(FETCH_INSTRUCCION);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
    anadir_a_buffer(paquete->buffer, &pid, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &pc, sizeof(uint32_t));
    enviar_paquete(paquete, socket_kernel_memory);
    liberar_paquete(paquete);

    //Se recibe la instrucción del Kernel Memory
    t_paquete* paquete_recibido = recibir_paquete(socket_kernel_memory);
    if(paquete_recibido == NULL) {
        log_error(logger, "Se desconectó el Kernel Memory durante FETCH.");
        exit(EXIT_FAILURE);
    }
    char* instruccion_recibida = extraer_buffer(paquete_recibido->buffer);
    liberar_paquete(paquete_recibido);

    return instruccion_recibida;
}

bool hay_interrupcion(uint32_t pid_actual) {
    pthread_mutex_lock(&mutex_interrupcion);
    bool resultado = interrupcion_pendiente && (pid_interrumpido == pid_actual);
    if(resultado) {
        interrupcion_pendiente = false;
    }
    pthread_mutex_unlock(&mutex_interrupcion);
    return resultado;
}
 
void* ciclo_de_instruccion(void* args) {
    sem_wait(&sem_cpu_libre);  //Asegura que la CPU ejecute un proceso a la vez
    uint32_t pid = *((uint32_t*)args);
    free(args);

    bool continuar_ejecutando = true;
    t_instruccion ultima_op = INST_UNKNOWN;
    char** parametros_syscall = NULL;
    char** parametros = NULL;
    t_params_io params_io = {0, 0};

    t_contexto_cpu contexto = contexto_solicitar(pid);
    //Inicializamos los registros
    registros_inicializar(contexto.registros, &(contexto.valores));
    contexto.pid = pid;

    while(continuar_ejecutando) {
        //FETCH
        uint32_t pc_antes = registros_leer(contexto.registros, "PC");
        char* instruccion = fetch(contexto.pid, pc_antes);
        if(instruccion == NULL) {
            log_error(logger, "Error: instrucción nula.");
            contexto_actualizar_en_memoria(&contexto);
            liberar_tabla_segmentos(&contexto);
            sem_post(&sem_cpu_libre);
            return NULL;
        }

        //DECODE
        parametros = string_split(instruccion, " ");
        t_instruccion op_code = decode_op(parametros[0]);
        log_info(logger, "PID: %u - Ejecutando: %s - %s", contexto.pid, parametros[0], instruccion + strlen(parametros[0]));

        //EXECUTE
        params_io = (t_params_io){0, 0};  //Resetear params_io en cada ciclo
        ejecutar_instruccion(op_code, parametros, &contexto, &params_io);

        free(instruccion);

        //Primero chequea seg_fault antes de modificar el PC
        if(contexto.seg_fault) {
            continuar_ejecutando = false;
            string_array_destroy(parametros);
            parametros = NULL;
        }
        else {
            //Solo sumar PC si no hubo seg_fault
            uint32_t pc_despues = registros_leer(contexto.registros, "PC");
            if (pc_antes == pc_despues) {
                registros_escribir(contexto.registros, "PC", pc_antes + 1);
            }

            //CHECK INTERRUPT O SYSCALL
            if(es_syscall(op_code)) {
                log_info(logger, "Syscall detectada. Devolviendo contexto al Kernel Scheduler...");
                parametros_syscall = parametros; //Se guarda parametros para dsp enviarlos
                ultima_op = op_code;
                continuar_ejecutando = false;
            } 
            else if(hay_interrupcion(contexto.pid)) {
                log_info(logger, "Interrupción recibida");
                ultima_op = op_code;
                continuar_ejecutando = false;
                string_array_destroy(parametros);
                parametros = NULL;
            } 
            else {
                string_array_destroy(parametros);
                parametros = NULL;
            }
        }
    }

    //Devolver contexto actualizado al Kernel Memory
    contexto_actualizar_en_memoria(&contexto);
    //Devolver contexto actualizado al Kernel Scheduler
    if(contexto.seg_fault) {
        contexto_enviar_seg_fault(&contexto);
    }
    else if(parametros_syscall != NULL) {
        contexto_enviar_syscall(&contexto, ultima_op, parametros_syscall, &params_io);
        string_array_destroy(parametros_syscall);
    } 
    else {
        contexto_enviar_interrupcion(&contexto);
    }
    liberar_tabla_segmentos(&contexto);
    sem_post(&sem_cpu_libre);
    return NULL;
}