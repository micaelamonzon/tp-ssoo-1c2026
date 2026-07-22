#ifndef SEGMENTO_H_
#define SEGMENTO_H_

#include <pthread.h>
#include "proceso.h"

void crear_segmento(uint32_t pid, uint32_t id, uint32_t tamano, uint32_t base);
t_segmento* buscar_segmento (t_list* tabla, pthread_mutex_t* mutex, uint32_t id);
void finalizar_proceso(void* proceso);
t_segmento* buscar_segmento_por_direccion(t_list* tabla_de_segmentos, uint32_t direccion);
void eliminar_segmento(t_segmento* segmento);
void eliminar_segmento_individual(t_proceso_memoria* proceso, t_segmento* segmento);

#endif