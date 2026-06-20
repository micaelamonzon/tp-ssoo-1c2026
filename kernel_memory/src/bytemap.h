#ifndef BYTEMAP_H_
#define BYTEMAP_H_

#include "globales.h"
#include <utils/server.h> 
#include <utils/contexto.h>
#include <utils/mensajes.h>
#include <stdbool.h>
#include <string.h>
#include <commons/string.h>

void inicializar_bytemap();
void modificar_bytemap(uint32_t pid, uint32_t tamanio, uint32_t base);
void redimensionar_bytemap(uint32_t tamanio_nuevo, uint32_t tamanio_anterior);

#endif