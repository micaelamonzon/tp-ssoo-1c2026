#include "ciclo.h"

char* fetch(int socket_kernel_memory, uint32_t pid, uint32_t pc) {
    log_info(logger, "## PID: %u - FETCH - Program Counter: %u", pid, pc);

    //Se crea paquete para pedir instrucción al Kernel Memory
    t_paquete* paquete = crear_paquete(FETCH_INSTRUCCION);
    paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
    anadir_a_buffer(paquete->buffer, &pid, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &pc, sizeof(uint32_t));
    enviar_paquete(paquete, socket_kernel_memory);
    liberar_paquete(paquete);

    //Se recibe la instrucción del Kernel Memory
    t_paquete* paquete_recibido = recibir_paquete(socket_kernel_memory);
    char* instruccion_recibida = extraer_buffer(paquete_recibido->buffer);
    liberar_paquete(paquete_recibido);

    return instruccion_recibida;
}

bool hay_interrupcion(int socket_interrupt) {
    //Se chequea de forma no bloqueante si llegó una interrupción al socket
    uint8_t codigo;
    int bytes_recibidos = recv(socket_interrupt, &codigo, sizeof(uint8_t), MSG_DONTWAIT);
    
    if (bytes_recibidos > 0 && codigo == INTERRUMPIR_PROCESO) {
        return true;
    }
    
    return false;
}
 
void ciclo_de_instruccion(int socket_kernel_scheduler, int socket_kernel_memory, uint32_t pid) {
    bool continuar_ejecutando = true;
    bool fue_interrupcion = false;
    t_instruccion ultima_op = INST_UNKNOWN;
 
    //Pedimos el contexto al Kernel Memory y lo inicializamos
    t_contexto_cpu contexto = contexto_solicitar(socket_kernel_memory, pid);
    contexto.pid = pid;
    
    char** parametros_syscall = NULL; 
 
    while(continuar_ejecutando) {
        //FETCH
        uint32_t pc_antes = registros_leer(contexto.registros, "PC");
        char* instruccion = fetch(socket_kernel_memory, contexto.pid, pc_antes);

        if(instruccion == NULL) {
            log_error(logger, "Error: instrucción nula.");
            break;
        }
 
        //DECODE
        char** parametros = string_split(instruccion, " ");
        t_instruccion op_code = decode_op(parametros[0]);
 
        log_info(logger, "## PID: %u - Ejecutando: %s - %s", contexto.pid, parametros[0], instruccion + strlen(parametros[0]));
 
        //EXECUTE
        ejecutar_instruccion(op_code, parametros, &contexto);
 
        //Se actualiza el PC sumándole 1 si no fue modificado por la instrucción
        uint32_t pc_despues = registros_leer(contexto.registros, "PC");
        if (pc_antes == pc_despues) {
            registros_escribir(contexto.registros, "PC", pc_antes + 1);
        }
 
        //CHECK INTERRUPT O SYSCALL
        if(es_syscall(op_code)) {
            log_info(logger, "Syscall detectada. Devolviendo contexto al Kernel Scheduler...");
            parametros_syscall = string_duplicate_array(parametros); //Se guarda parametros para dsp enviarlos
            fue_interrupcion = false;
            ultima_op = op_code;
            continuar_ejecutando = false;
        } 
        else if(hay_interrupcion(socket_kernel_scheduler)) {
            log_info(logger, "## Interrupción recibida");
            fue_interrupcion = true;
            ultima_op = op_code;
            continuar_ejecutando = false;
        }
 
        //Se libera la memoria de la instrucción actual
        string_array_destroy(parametros);
        free(instruccion);
    }

    //Devolver contexto actualizado al Kernel Scheduler y al Kernel Memory
    contexto_actualizar_en_memoria(socket_kernel_memory, &contexto);
    if(fue_interrupcion) {
        contexto_enviar_desalojo(socket_kernel_scheduler, &contexto);
    } 
    else if(parametros_syscall != NULL) {
        contexto_enviar_syscall(socket_kernel_scheduler, &contexto, ultima_op, parametros_syscall);
        string_array_destroy(parametros_syscall);
    }
}