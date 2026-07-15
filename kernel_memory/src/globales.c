#include <stdio.h>
#include "globales.h"
#include <utils/acceso_memoria.h>
//Config
uint16_t segment_max_size;
char* allocation_strategy;

//Mutex
pthread_mutex_t mutex_lista_cpus;
pthread_mutex_t mutex_lista_memory_sticks;
pthread_mutex_t mutex_lista_procesos;
pthread_mutex_t mutex_mapa_segmentos;

//Semáforos
sem_t finalizar;
int contador_clientes;
pthread_mutex_t mutex_contador_clientes;


//Memoria
uint16_t segment_max_size;
t_list* lista_procesos;
t_list* lista_huecos;
t_list* lista_mapa_segmento;

//Sockets
int socket_kernel_memory;
int socket_kernel_scheduler;
int socket_swap;

//Hilos
pthread_t hilo_scheduler;
pthread_t hilo_swap;
pthread_t hilo_clientes;

// Listas
t_list* lista_data_memory_sticks;
t_list* lista_data_cpus;

// Chequeo de sistema
bool sistema_finalizado;
bool sistema_listo;

//Mutex
pthread_mutex_t mutex_lista_cpus;
pthread_mutex_t mutex_lista_memory_sticks;
pthread_mutex_t mutex_lista_procesos;
pthread_mutex_t mutex_mapa_segmentos;