#ifndef SEGMENTO_H_
#define SEGMENTO_H_

#include "proceso.h"
typedef struct {
    uint8_t id;          
    uint32_t base;         // direccion fisica donde empieza
    uint32_t limite;       // tamaño maximo en bytes
} t_segmento;

void crear_segmento(uint32_t pid, uint32_t id, uint32_t tamano, uint32_t base);
void eliminar_segmento(t_proceso_memoria* proceso, t_segmento* segmento);
t_segmento* buscar_segmento (t_list* tabla, uint32_t id);
void finalizar_proceso(uint32_t pid);

#endif