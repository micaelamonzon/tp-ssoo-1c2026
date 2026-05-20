#ifndef MAIN_H
#define MAIN_H

#include <utils/cliente.h>
#include <utils/mensajes.h>
#include <stdlib.h>

//Configs
t_config* config;
t_log* logger;
t_log_level log_level;
char* ip_kernel_memory;
char* puerto_kernel_memory;
char* ip_memory_stick;
char* puerto_memory_stick;
char* ip_kernel_scheduler;
char* puerto_kernel_scheduler;

// Sockets 
int socket_kernel_scheduler;
int socket_kernel_memory;

int32_t id_cpu;

void conexion_kernel_scheduler();
void conexion_kernel_memory();
void obtenerConfig(char*);
void handshake(int);

#endif