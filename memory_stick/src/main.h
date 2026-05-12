#ifndef MAIN_H
#define MAIN_H

#include <utils/cliente.h>
#include <utils/mensajes.h>
#include <utils/contexto.h>
#include <utils/registros.h>
#include <utils/contexto.h>
#include <stdlib.h>

t_config* config;
t_log* logger;
t_log_level log_level;
char* ip_kernel_memory;
char* puerto_kernel_memory;
char* ip_memory_stick;
char* puerto_memory_stick;

int32_t tamano_memoria;
void* espacio_reservado;

void handshake_memory(int);
void atender_cpu(int);
void obtenerConfig(char*);

#endif