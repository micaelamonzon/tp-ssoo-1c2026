#ifndef MAIN_H
#define MAIN_H

#include <utils/cliente.h>
#include <utils/mensajes.h>
#include <stdlib.h>
#include <pthread.h>

//Config
t_config* config;
t_log* logger;
t_log_level log_level;

//Puertos Sockets
char* ip_kernel_memory;
char* puerto_kernel_memory;
int socket_kernel_memory;

//Hilo para atender servidor
pthread_t hilo_kernel_memory;


void obtenerConfig();
void conexion_kernel_memory();
void handshake(int);
void* atender_kernel_memory(void*);

#endif