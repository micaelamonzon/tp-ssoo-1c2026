#include "contexto.h"

t_contexto_cpu contexto_solicitar(int socket_kernel_memory, uint32_t pid) {
    t_contexto_cpu contexto;
    contexto.pid = pid;

    //Pedimos el contexto a Kernel Memory
    t_paquete* paquete = crear_paquete(SOLICITAR_CONTEXTO);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &pid, sizeof(uint32_t));
    enviar_paquete(paquete, socket_kernel_memory);
    liberar_paquete(paquete);

    //Se reciben los registros actualizados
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

    //Inicializamos los registros
    registros_inicializar(contexto.registros, &contexto.valores);

    return contexto;
}

void contexto_enviar_desalojo(int socket_kernel_scheduler, t_contexto_cpu* contexto, bool fue_interrupcion, t_instruccion op_code_desalojo) {
    t_paquete* paquete_devolucion;
    
    //Motivo por el que se manda paquete
    if(fue_interrupcion) {
        paquete_devolucion = crear_paquete(PROCESO_DESALOJADO);
    } 
    else {
        paquete_devolucion = crear_paquete(obtener_cop_syscall(op_code_desalojo));
    }

    //Calculamos el tamaño del buffer
    uint32_t tamano_buffer = sizeof(uint32_t) + sizeof(t_registros_cpu);
    paquete_devolucion->buffer = crear_buffer(tamano_buffer);

    //Serializamos todo el contexto actual
    anadir_a_buffer(paquete_devolucion->buffer, &(contexto->pid), sizeof(uint32_t));
    anadir_a_buffer(paquete_devolucion->buffer, &(contexto->valores.PC), sizeof(uint32_t));
    anadir_a_buffer(paquete_devolucion->buffer, &(contexto->valores.AX), sizeof(uint8_t));
    anadir_a_buffer(paquete_devolucion->buffer, &(contexto->valores.BX), sizeof(uint8_t));
    anadir_a_buffer(paquete_devolucion->buffer, &(contexto->valores.CX), sizeof(uint8_t));
    anadir_a_buffer(paquete_devolucion->buffer, &(contexto->valores.DX), sizeof(uint8_t));
    anadir_a_buffer(paquete_devolucion->buffer, &(contexto->valores.EAX), sizeof(uint32_t));
    anadir_a_buffer(paquete_devolucion->buffer, &(contexto->valores.EBX), sizeof(uint32_t));
    anadir_a_buffer(paquete_devolucion->buffer, &(contexto->valores.ECX), sizeof(uint32_t));
    anadir_a_buffer(paquete_devolucion->buffer, &(contexto->valores.EDX), sizeof(uint32_t));
    anadir_a_buffer(paquete_devolucion->buffer, &(contexto->valores.SI), sizeof(uint32_t));
    anadir_a_buffer(paquete_devolucion->buffer, &(contexto->valores.DI), sizeof(uint32_t));

    //Enviamos el contextp al Scheduler
    enviar_paquete(paquete_devolucion, socket_kernel_scheduler);
    liberar_paquete(paquete_devolucion);
}