#ifndef MAIN_H_
#define MAIN_H_

#include <utils/cliente.h>
#include <utils/server.h>
#include <utils/protocolo.h>

t_config* config;
t_log* logger;
t_log_level log_level;
char* ip_kernel_memory;
char* puerto_kernel_memory;
char* ip_kernel_scheduler;
char* puerto_kernel_scheduler;

void obtenerConfig();
void recibirHandshake(int socket, t_modulo modulo_cliente);

#endif