#ifndef MAIN_H
#define MAIN_H

#include <utils/cliente.h>
#include <utils/protocolo.h>

t_config* config;
t_log* logger;
t_log_level log_level;
char* ip_kernel_scheduler;
char* puerto_kernel_scheduler;

void obtenerConfig();

#endif