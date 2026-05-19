#ifndef CICLO_H
#define CICLO_H

#include <utils/mensajes.h>
#include <stdint.h>
#include <commons/string.h>
#include "registros.h"
#include "instrucciones.h"

t_log* logger; 

//Se define la estructura para el contexto de ejecución
typedef struct {
    uint32_t pid; 
    t_registros_cpu valores;
    t_registro registros[CANT_REGISTROS];
} t_contexto_cpu;

t_contexto_cpu contexto(int, uint32_t);
char* fetch(int, uint32_t, uint32_t);
char* extraer_buffer(t_buffer*);
void ciclo_de_instruccion(int, int, int, uint32_t);
bool hay_interrupcion(int);

#endif