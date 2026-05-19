#include <stdio.h>
#include "globales.h"

int socket_kernel_memory;
int socket_kernel_scheduler;

t_list* lista_hilos_memory_sticks;
t_list* lista_data_memory_sticks;
t_list* lista_hilos_cpus;

int socket_swap;

pthread_t hilo_scheduler;
pthread_t hilo_swap;

pthread_t hilo_clientes;