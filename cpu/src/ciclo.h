#ifndef CICLO_H
#define CICLO_H

#include <utils/mensajes.h>
#include <stdint.h>
#include <commons/string.h>
#include "registros.h"
#include <utils/contexto.h>
#include "manejar_contexto.h"
#include "instrucciones.h"
#include "globals.h"

extern t_log* logger; 

char* fetch(uint32_t, uint32_t);
void* ciclo_de_instruccion(void*);
bool hay_interrupcion(uint32_t);
void ejecutar_instruccion(t_instruccion, char**, t_contexto_cpu*); 

#endif