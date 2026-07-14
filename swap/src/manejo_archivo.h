#ifndef MANEJO_ARCHIVO_H
#define MANEJO_ARCHIVO_H

#include <stdio.h>
#include <commons/log.h>
#include <stdlib.h>
#include <string.h>
#include "globales.h"


void iniciar_archivo();
bool escribir_archivo(int nro_bloque, char* contenido)
void* leer_archivo(int nro_bloque);

#endif