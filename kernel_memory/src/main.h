#ifndef MAIN_H_
#define MAIN_H_

#include <utils/server.h> 
#include <utils/mensajes.h>
#include <pthread.h>
#include <commons/collections/list.h>
#include "atender_clientes.h"
#include <string.h>

t_config* config;
t_log* logger;
t_log_level log_level;
char* puerto_kernel_memory;
char* ip_kernel_memory;


void obtenerConfig(char*);


#endif