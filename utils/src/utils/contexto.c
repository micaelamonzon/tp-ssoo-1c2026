#include "contexto.h"

uint32_t tamano_buffer_registros(){
    return (uint32_t) sizeof(uint32_t)*7 + sizeof(uint8_t)*4;
}

uint32_t tamanio_segmento(){
    return (uint32_t) sizeof(uint8_t) + sizeof(uint32_t)*3;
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

void anadir_paquete_registros(t_paquete *paquete, t_registros_cpu *registros){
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

    printf("\n Se reciben %d segmentos \n", cantidad);

    for (uint32_t i = 0; i < cantidad; i++) {
        t_segmento* segmento = malloc(sizeof(t_segmento));
        leer_buffer(paquete->buffer, &segmento->id, sizeof(uint32_t));
        leer_buffer(paquete->buffer, &segmento->ubicacion, sizeof(uint8_t));
        leer_buffer(paquete->buffer, &segmento->base, sizeof(uint32_t));
        leer_buffer(paquete->buffer, &segmento->tamano, sizeof(uint32_t));
        list_add(tabla, segmento);
    }

    return tabla;
}

void anadir_paquete_tabla_segmentos(t_paquete *paquete, t_list *tabla_segmentos) {
    uint32_t cantidad = list_size(tabla_segmentos);
    anadir_a_buffer(paquete->buffer, &cantidad, sizeof(uint32_t)); // Cantidad de segmentos

    for (uint32_t i = 0; i < cantidad; i++) {
        t_segmento* segmento = list_get(tabla_segmentos, i);
        anadir_a_buffer(paquete->buffer, &segmento->id, sizeof(uint32_t));
        anadir_a_buffer(paquete->buffer, &segmento->ubicacion, sizeof(uint8_t));
        anadir_a_buffer(paquete->buffer, &segmento->base, sizeof(uint32_t));
        anadir_a_buffer(paquete->buffer, &segmento->tamano, sizeof(uint32_t));
    }
}

void liberar_tabla_segmentos(t_list** tabla_segmentos) {
    if(*tabla_segmentos != NULL) {
        list_destroy_and_destroy_elements(*tabla_segmentos, free);
        *tabla_segmentos = NULL;
    }
}

t_paquete* crear_paquete_con_pid(t_codigo_operacion codigo_operacion, uint32_t pid) {
    t_paquete* paquete = crear_paquete(codigo_operacion);
    paquete->buffer = crear_buffer(sizeof(uint32_t));
    anadir_a_buffer(paquete->buffer, &pid, sizeof(uint32_t));
    return paquete;
}

uint32_t leer_pid_de_paquete(t_paquete* paquete) {
    uint32_t pid;
    leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
    liberar_paquete(paquete);
    return pid;
}