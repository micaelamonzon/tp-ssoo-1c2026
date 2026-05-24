#include "contexto.h"

int tamano_buffer_registros(){
    return sizeof(uint32_t)*7+sizeof(uint8_t)*4;
}

void leer_paquete_registros(t_paquete *paquete, t_registros_cpu *registros){
    leer_buffer(paquete->buffer, &registros->pc, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &registros->ax, sizeof(uint8_t));
    leer_buffer(paquete->buffer, &registros->bx, sizeof(uint8_t));
    leer_buffer(paquete->buffer, &registros->cx, sizeof(uint8_t));
    leer_buffer(paquete->buffer, &registros->dx, sizeof(uint8_t));
    leer_buffer(paquete->buffer, &registros->eax, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &registros->ebx, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &registros->ecx, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &registros->edx, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &registros->si, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &registros->di, sizeof(uint32_t));
}

void aniadir_paquete_registros(t_paquete *paquete, t_registros_cpu *registros){
    anadir_a_buffer(paquete->buffer, &registros->pc, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &registros->ax, sizeof(uint8_t));
    anadir_a_buffer(paquete->buffer, &registros->bx, sizeof(uint8_t));
    anadir_a_buffer(paquete->buffer, &registros->cx, sizeof(uint8_t));
    anadir_a_buffer(paquete->buffer, &registros->dx, sizeof(uint8_t));
    anadir_a_buffer(paquete->buffer, &registros->eax, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &registros->ebx, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &registros->ecx, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &registros->edx, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &registros->si, sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &registros->di, sizeof(uint32_t));
}
