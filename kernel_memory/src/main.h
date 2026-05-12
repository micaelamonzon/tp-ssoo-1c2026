#ifndef MAIN_H_
#define MAIN_H_

#include <utils/server.h> 
#include <utils/mensajes.h>

t_config* config;
t_log* logger;
t_log_level log_level;
char* puerto_kernel_memory;
char* ip_kernel_memory;

void obtenerConfig();
void identificar_cliente(int);

void enviar_contexto_cpu(t_contexto *contexto);

#endif