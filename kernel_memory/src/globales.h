#ifndef GLOBALES_H_
#define GLOBALES_H_

#include <commons/collections/list.h>
#include <pthread.h>
#include <stdint.h>
#include <semaphore.h>
#include <utils/acceso_memoria.h>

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
extern char* script_basepath;
extern uint compaction_delay;;

//Semáforos
extern sem_t finalizar;
extern sem_t esperar_ks;
extern int contador_clientes;
extern pthread_mutex_t mutex_contador_clientes;
extern pthread_mutex_t mutex_finalizar_proceso;

//Mutex
extern pthread_mutex_t mutex_lista_cpus;
extern pthread_mutex_t mutex_lista_memory_sticks;
extern pthread_mutex_t mutex_lista_procesos;
extern pthread_mutex_t mutex_mapa_segmentos;
extern pthread_mutex_t mutex_tabla_huecos;

//Memoria
extern t_list* lista_huecos;
extern t_list* lista_procesos;
extern t_list* lista_mapa_segmento;


//Sockets
extern int socket_kernel_memory;
extern int socket_kernel_scheduler;
extern int socket_swap;
extern int socket_kernel_scheduler_notif;

//Hilos
extern pthread_t hilo_scheduler;
extern pthread_t hilo_scheduler_notif;
extern pthread_t hilo_swap;
extern pthread_t hilo_clientes;

//Listas
extern t_list* lista_data_memory_sticks;
extern t_list* lista_data_cpus;

// Chequeo de sistema
extern bool sistema_corrupto;
extern bool sistema_listo;

#endif