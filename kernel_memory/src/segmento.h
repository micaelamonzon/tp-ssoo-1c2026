#ifndef SEGMENTO_H_
#define SEGMENTO_H_

#include <utils/server.h> 
#include <utils/contexto.h>
#include <utils/mensajes.h>
#include "atender_clientes.h"
#include "globales.h"
#include <commons/collections/list.h>

typedef enum {
    SEG_CODIGO  = 0, //lectura
    SEG_DATOS   = 1, //lectura y escritura
    SEG_PILA    = 2  //lectura y escritura 
} tipo_segmento;

typedef struct {
    uint8_t id;          
    uint32_t base;         // direccion fisica donde empieza
    uint32_t limite;       // tamaño maximo en bytes
} t_segmento;

void crear_segmento(uint32_t pid, uint32_t id, uint32_t tamano, t_hueco* hueco);
void eliminar_segmento(uint32_t pid, uint32_t id);
t_segmento* buscar_segmento (t_list* tabla, uint32_t id);
void finalizar_proceso(uint32_t pid);

#endif