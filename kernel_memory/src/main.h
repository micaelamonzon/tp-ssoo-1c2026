#ifndef MAIN_H_
#define MAIN_H_

#include <utils/server.h> 
#include <utils/contexto.h>
#include <utils/mensajes.h>
#include "atender_clientes.h"
#include "proceso.h"
#include "memoria.h"

t_config* config;
t_log_level log_level;
char* puerto_kernel_memory;
char* ip_kernel_memory;
uint segment_max_size;
char* allocation_strategy;
uint instruction_delay;
uint compaction_delay;
char* script_basepath;


void obtenerConfig();
void identificar_cliente(int);

#endif