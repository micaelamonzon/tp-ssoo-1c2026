#ifndef SEGMENTO_H_
#define SEGMENTO_H_

#include "proceso.h"

void crear_segmento(uint32_t pid, uint32_t id, uint32_t tamano, uint32_t base);
void eliminar_segmento(t_proceso_memoria* proceso, t_segmento* segmento);
t_segmento* buscar_segmento (t_list* tabla, uint32_t id);
void finalizar_proceso(uint32_t pid);
t_segmento* buscar_segmento_por_direccion(t_list* tabla_de_segmentos, uint32_t direccion);

#endif