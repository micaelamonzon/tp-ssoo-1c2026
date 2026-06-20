#ifndef GLOBALES_H_
#define GLOBALES_H_

#include <commons/collections/list.h>
#include <pthread.h>
#include <stdint.h>

//Config
extern char* allocation_strategy;
extern uint16_t segment_max_size;

//Mutex
extern pthread_mutex_t mutex_lista_cpus;
extern pthread_mutex_t mutex_lista_memory_sticks;
extern pthread_mutex_t mutex_lista_procesos;
extern pthread_mutex_t mutex_bytemap;

//Memoria
extern t_list* lista_huecos;
extern t_list* lista_memory_sticks;
extern t_list* lista_procesos;


//Sockets
extern int socket_kernel_memory;
extern int socket_kernel_scheduler;
extern int socket_swap;

//Hilos
extern t_list* lista_hilos_memory_sticks;
extern pthread_t hilo_scheduler;
extern pthread_t hilo_swap;
extern pthread_t hilo_clientes;

//Listas
extern t_list* lista_data_memory_sticks;
extern t_list* lista_data_cpus;
extern t_list* lista_procesos;

//bytemap
extern uint8_t* bytemap;

#endif