#ifndef MAIN_H
#define MAIN_H

#include "atender.h"
#include "globals.h"
#include "memoria.h"
#include <utils/cliente.h>
#include <utils/server.h>
#include <utils/mensajes.h>
#include <utils/contexto.h>
#include <stdlib.h>
#include <pthread.h>
#include <libgen.h>
#include <string.h>

t_config* config;
char* ip_kernel_memory;
char* puerto_kernel_memory;
char* ip_memory_stick;
char* puerto_memory_stick;

void handshake_memory(int);
void obtenerConfig(char*);

#endif