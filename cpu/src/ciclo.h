#ifndef CICLO_H
#define CICLO_H

#include <utils/mensajes.h>
#include <stdint.h>
#include <commons/string.h>
#include "registros.h"
#include <utils/contexto.h>
#include "utils/contexto.h"
#include "instrucciones.h"

extern t_log* logger; 

char* fetch(int, uint32_t, uint32_t);
void ciclo_de_instruccion(int, int, uint32_t);
bool hay_interrupcion(int);
void ejecutar_instruccion(t_instruccion, char**, t_contexto_cpu*); 

#endif