#include "ciclo.h"

void fetch(uint32_t pid, uint32_t pc) {
    log_info(logger, "PID: %u - FETCH - Program Counter: %u", pid, pc);

    //Se crea paquete para pedir instrucción al Kernel Memory
    t_paquete* paquete = crear_paquete(FETCH_INSTRUCCION);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
    anadir_a_buffer(paquete->buffer, &pid, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &pc, sizeof(uint32_t));
    enviar_paquete(paquete, socket_kernel_memory);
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

    t_contexto_cpu contexto;
    contexto.tabla_segmentos = NULL;
    contexto.seg_fault = false;

    contexto_solicitar(pid);
    sem_wait(&sem_contexto);

    pthread_mutex_lock(&mutex_contexto);
    contexto = contexto_recibido;
    contexto_recibido.tabla_segmentos = NULL;
    pthread_mutex_unlock(&mutex_contexto);

    //Inicializamos los registros
    registros_inicializar(contexto.registros, &(contexto.valores));
    contexto.pid = pid;

    while(continuar_ejecutando) {
        //FETCH
        uint32_t pc_antes = registros_leer(contexto.registros, "PC");
        fetch(contexto.pid, pc_antes);
        sem_wait(&sem_fetch);

        pthread_mutex_lock(&mutex_instruccion);
        char* instruccion = instruccion_recibida;
        instruccion_recibida = NULL;
        pthread_mutex_unlock(&mutex_instruccion);

        if(instruccion == NULL) { //TODO: revisar sino se queda colgada, por eso tiro error seg_fault, no porque este bien
            log_error(logger, "PID: %u - Error: instrucción nula (PC fuera de rango).", contexto.pid);
            contexto.seg_fault = true; 
            contexto_actualizar_en_memoria(&contexto);
            contexto_enviar_seg_fault(&contexto);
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