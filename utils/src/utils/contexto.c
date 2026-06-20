#include "contexto.h"

int tamano_buffer_registros(){
    return sizeof(uint32_t)*7+sizeof(uint8_t)*4;
}

int tamanio_segmento(){
    return sizeof(uint8_t)+sizeof(uint32_t)*2;
}

void aniadir_paquete_tabla_segmentos(t_paquete* paquete, t_list* tabla_segmentos){
    t_list_iterator* iterador=list_iterator_create(tabla_segmentos);
    while(list_iterator_has_next(iterador))
    {
        t_segmento* aux= list_iterator_next(iterador);
        anadir_a_buffer(paquete->buffer, &aux->id, sizeof(uint8_t));
        anadir_a_buffer(paquete->buffer, &aux->base, sizeof(uint32_t));
        anadir_a_buffer(paquete->buffer, &aux->tamano, sizeof(uint32_t));
    }
    list_iterator_destroy(iterador);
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

t_list* leer_paquete_tabla_segmentos(t_paquete *paquete) {
    t_list* tabla = list_create();

    uint32_t cantidad;
    leer_buffer(paquete->buffer, &cantidad, sizeof(uint32_t));

    for (uint32_t i = 0; i < cantidad; i++) {
        t_segmento* segmento = malloc(sizeof(t_segmento));
        leer_buffer(paquete->buffer, &segmento->id, sizeof(uint32_t));
        leer_buffer(paquete->buffer, &segmento->base, sizeof(uint32_t));
        leer_buffer(paquete->buffer, &segmento->limite, sizeof(uint32_t));
        list_add(tabla, segmento);
    }

    return tabla;
}

void anadir_paquete_tabla_segmentos(t_paquete *paquete, t_list *tabla_segmentos) {
    uint32_t cantidad = list_size(tabla_segmentos);
    anadir_a_buffer(paquete->buffer, &cantidad, sizeof(uint32_t));

    for (uint32_t i = 0; i < cantidad; i++) {
        t_segmento* segmento = list_get(tabla_segmentos, i);
        anadir_a_buffer(paquete->buffer, &segmento->id, sizeof(uint32_t));
        anadir_a_buffer(paquete->buffer, &segmento->base, sizeof(uint32_t));
        anadir_a_buffer(paquete->buffer, &segmento->limite, sizeof(uint32_t));
    }
}