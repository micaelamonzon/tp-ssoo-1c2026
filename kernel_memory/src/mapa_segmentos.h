#ifndef MAPA_SEGMENTOS_H_
#define MAPA_SEGMENTOS_H_

#include "globales.h"
#include <utils/server.h> 
#include <utils/contexto.h>
#include <utils/mensajes.h>
#include <stdbool.h>
#include <string.h>
#include <commons/string.h>

typedef struct {
    uint32_t pid;
    uint8_t id;
    uint32_t base;      // direccion donde empieza el hueco
    uint32_t tamanio;   // cuantos bytes libres hay
} t_mapa_segmento;

void inicializar_mapa_segmentos();
void modificar_mapa_segmentos(uint32_t pid, uint8_t id, uint32_t base);
void agregar_mapa_segmentos(uint32_t pid, uint8_t id, uint32_t tamanio, uint32_t base);
void eliminar_mapa_segmentos_proceso(uint32_t pid);
void eliminar_mapa_segmentos(uint32_t base);
int buscar_pid_mapa_segmento(uint32_t base);

#endif