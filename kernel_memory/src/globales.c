#include <stdio.h>
#include "globales.h"

//Memoria
uint total_memoria;

//Sockets
int socket_kernel_memory;
int socket_kernel_scheduler;
int socket_swap;

//Hilos
t_list* lista_data_memory_sticks;
t_list* lista_data_cpus;

pthread_t hilo_scheduler;
pthread_t hilo_swap;
pthread_t hilo_clientes;