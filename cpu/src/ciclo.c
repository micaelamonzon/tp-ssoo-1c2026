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