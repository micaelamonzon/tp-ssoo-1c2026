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
    uint8_t id;           // 0 codigo (lectura), 1 datos (lectura y escritura) y 2 pila (lectura y escritura)
    uint32_t base;         // direccion fisica donde empieza
    uint32_t limite;       // tamaño maximo en bytes
} segmento;

#endif