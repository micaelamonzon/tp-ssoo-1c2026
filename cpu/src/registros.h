#ifndef REGISTROS_H
#define REGISTROS_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <utils/contexto.h>

#define CANT_REGISTROS 11

void registros_inicializar(t_registro*, t_registros_cpu*);
t_registro* registros_buscar(t_registro*, const char*);
uint32_t registros_leer(t_registro*, const char*);
void registros_escribir(t_registro*, const char*, uint32_t);
size_t registros_obtener_tamano(t_registro*, const char*);

#endif