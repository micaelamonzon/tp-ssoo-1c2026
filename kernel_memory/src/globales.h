#ifndef GLOBALES_H_
#define GLOBALES_H_

#include <commons/collections/list.h>
#include <pthread.h>
#include <stdint.h>

// t_data de cpu y memory
typedef struct{
    pthread_t hilo_cpu;
    int socket;
    int id;
}t_data_cpu;

typedef struct {
    t_data_memory_stick* ms;
    int socket_cpu;
} t_aux_envio_ms;

//Config
extern char* allocation_strategy;
extern uint16_t segment_max_size;

//Mutex
extern pthread_mutex_t mutex_lista_cpus;
extern pthread_mutex_t mutex_lista_memory_sticks;
extern pthread_mutex_t mutex_lista_procesos;
extern pthread_mutex_t mutex_mapa_segmentos;

//Memoria
extern t_list* lista_huecos;
extern t_list* lista_memory_sticks;
extern t_list* lista_procesos;
extern t_list* lista_mapa_segmento;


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

// Chequeo de sistema
extern bool sistema_finalizado;
extern bool sistema_listo;

#endif