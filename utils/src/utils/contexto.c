#include "contexto.h"

void leer_paquete_contexto(t_paquete *paquete, t_pcb *contexto){
    leer_buffer(paquete->buffer, &contexto->pid, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &contexto->prioridad, sizeof(uint32_t));
    leer_paquete_registros(paquete, &contexto->registros);
    leer_paquete_string(paquete, contexto->path_instrucciones);
    leer_buffer(paquete->buffer, &contexto->estado, sizeof(t_estado));
}

void leer_paquete_registros(t_paquete *paquete, t_registros_cpu *registros){
    leer_buffer(paquete->buffer, &registros->pc, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &registros->ax, sizeof(uint8_t));
    leer_buffer(paquete->buffer, &registros->bx, sizeof(uint8_t));
    leer_buffer(paquete->buffer, &registros->cx, sizeof(uint8_t));
    leer_buffer(paquete->buffer, &registros->dc, sizeof(uint8_t));
    leer_buffer(paquete->buffer, &registros->eax, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &registros->ebx, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &registros->ecx, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &registros->edx, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &registros->si, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &registros->di, sizeof(uint32_t));
}
void crear_paquete_contexto(t_paquete *paquete, t_pcb *contexto){
    paquete->buffer = crear_buffer(sizeof(int32_t)+   //pid
                                    sizeof(int32_t)+ //prioridad
                                    sizeof(int32_t)*7 + sizeof(int8_t)*4 + // registros
                                    sizeof(char)*string_length(contexto->path_instrucciones)+1 +
                                    sizeof(t_estado)); //estado

    anadir_a_buffer(paquete->buffer, &contexto->pid, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &contexto->prioridad, sizeof(uint32_t));
    aniadir_paquete_registros(paquete, &contexto->registros);
    aniadir_paquete_string(paquete, contexto->path_instrucciones);
    anadir_a_buffer(paquete->buffer, &contexto->estado, sizeof(t_estado));
}
void aniadir_paquete_registros(t_paquete *paquete, t_registros_cpu *registros){
    anadir_a_buffer(paquete->buffer, &registros->ax, sizeof(uint8_t));
    anadir_a_buffer(paquete->buffer, &registros->pc, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &registros->bx, sizeof(uint8_t));
    anadir_a_buffer(paquete->buffer, &registros->cx, sizeof(uint8_t));
    anadir_a_buffer(paquete->buffer, &registros->dc, sizeof(uint8_t));
    anadir_a_buffer(paquete->buffer, &registros->eax, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &registros->ebx, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &registros->ecx, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &registros->edx, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &registros->si, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &registros->di, sizeof(uint32_t));
}
