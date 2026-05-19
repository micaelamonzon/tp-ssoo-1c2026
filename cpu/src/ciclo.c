#include "ciclo.h"

t_contexto_cpu contexto(int socket_kernel_memory, uint32_t pid) {
    t_contexto_cpu contexto;

    //Pedimos el contexto
    t_paquete* paquete = crear_paquete(SOLICITAR_CONTEXTO);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &pid, sizeof(uint32_t));
    enviar_paquete(paquete, socket_kernel_memory);
    liberar_paquete(paquete);

    //Se reciben los registros
    t_paquete* paquete_recibido = recibir_paquete(socket_kernel_memory);
    leer_buffer(paquete_recibido->buffer, &contexto.valores.PC, sizeof(uint32_t));
    leer_buffer(paquete_recibido->buffer, &contexto.valores.AX, sizeof(uint8_t));
    leer_buffer(paquete_recibido->buffer, &contexto.valores.BX, sizeof(uint8_t));
    leer_buffer(paquete_recibido->buffer, &contexto.valores.CX, sizeof(uint8_t));
    leer_buffer(paquete_recibido->buffer, &contexto.valores.DX, sizeof(uint8_t));
    leer_buffer(paquete_recibido->buffer, &contexto.valores.EAX, sizeof(uint32_t));
    leer_buffer(paquete_recibido->buffer, &contexto.valores.EBX, sizeof(uint32_t));
    leer_buffer(paquete_recibido->buffer, &contexto.valores.ECX, sizeof(uint32_t));
    leer_buffer(paquete_recibido->buffer, &contexto.valores.EDX, sizeof(uint32_t));
    leer_buffer(paquete_recibido->buffer, &contexto.valores.SI, sizeof(uint32_t));
    leer_buffer(paquete_recibido->buffer, &contexto.valores.DI, sizeof(uint32_t));
    liberar_paquete(paquete_recibido);

    // Inicializamos los registros
    registros_inicializar(contexto.registros, &contexto.valores);

    return contexto;
}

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

char* extraer_buffer(t_buffer* buffer) {
    uint32_t length;
    leer_buffer(buffer, &length, sizeof(uint32_t));
    char* texto = malloc(length);
    leer_buffer(buffer, texto, length);
    return texto;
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

void ciclo_de_instruccion(int socket_kernel_dispatch, int socket_kernel_interrupt, int socket_kernel_memory, uint32_t pid) {
    bool continuar_ejecutando = true;

    //Pedimos el contexto y lo inicializamos
    t_contexto_cpu ctx = contexto(socket_kernel_memory, pid);
    ctx.pid = pid; 

    while (continuar_ejecutando) {
        //Se busca la próxima instrucción a ejecutar
        uint32_t pc_antes = registros_leer(ctx.registros, "PC");
        char* instruccion = fetch(socket_kernel_memory, ctx.pid, pc_antes);
        
        if (instruccion == NULL) {
            log_error(logger, "Error: instrucción nula.");
            break;
        }

        //Se obtienen los parámetros y se decodifica la instrucción
        char** parametros = string_split(instruccion, " ");
        t_instruccion op_code = decode_op(parametros[0]);

        log_info(logger, "## PID: %u - Ejecutando: %s - %s", ctx.pid, parametros[0], instruccion + strlen(parametros[0]));

        //Se ejecuta la instrucción
        ejecutar_instruccion(op_code, parametros, &ctx);

        //Se actualiza el PC sumándole 1 si no fue modificado por la instrucción
        uint32_t pc_despues = registros_leer(ctx.registros, "PC");
        if (pc_antes == pc_despues) {
            registros_escribir(ctx.registros, "PC", pc_antes + 1);
        }

        //Se verifica si la instrucción es una Syscall y se devuelve el contexto al Kernel
        if (es_syscall(op_code)) {
            log_info(logger, "Syscall detectada. Devolviendo contexto al Kernel...");
            continuar_ejecutando = false;
        } 
        
        //Se chequea si el Kernel Scheduler nos envió una interrupción
        else if (hay_interrupcion(socket_kernel_interrupt)) {
            log_info(logger, "## Interrupción recibida");
            continuar_ejecutando = false;
        }

        //Liberamos la memoria de la instrucción actual
        string_array_destroy(parametros);
        free(instruccion);
    }
}