#ifndef GLOBALES_H_
#define GLOBALES_H_

#include <commons/collections/list.h>
#include <pthread.h>

//SOCKETS
extern int socket_kernel_memory;
extern int socket_kernel_scheduler;
extern t_list* lista_memory_sticks;
extern t_list* lista_cpus;
extern int socket_swap;
extern pthread_t hilo_clientes;

#endif