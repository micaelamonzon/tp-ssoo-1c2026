#ifndef MAIN_H_
#define MAIN_H_

#include <utils/server.h> 
#include <utils/contexto.h>
#include <utils/mensajes.h>
#include "atender_clientes.h"
#include "proceso.h"

t_config* config;
t_log_level log_level;
char* puerto_kernel_memory;
char* ip_kernel_memory;
int cliente;

void obtenerConfig();
void identificar_cliente(int);

#endif