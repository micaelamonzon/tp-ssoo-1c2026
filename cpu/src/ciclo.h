#ifndef CICLO_H
#define CICLO_H

#include <utils/mensajes.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "registros.h"

t_log* logger;

t_registros_cpu contexto(int, uint32_t);
char* fetch(int, uint32_t, uint32_t);

#endif