#ifndef MAIN_H_
#define MAIN_H_

#include <utils/server.h> 
#include <utils/mensajes.h>
#include <pthread.h>
#include <commons/collections/list.h>

typedef struct t_data_cpu
{
    int socket;
    int id;
};


t_config* config;
t_log* logger;
t_log_level log_level;
char* puerto_kernel_memory;
char* ip_kernel_memory;
t_list* lista_memory_sticks;
t_list* lista_cpus;
int socket_kernel_scheduler;



void obtenerConfig();

#endif