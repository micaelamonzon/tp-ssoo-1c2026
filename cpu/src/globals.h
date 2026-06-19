#ifndef GLOBALS_H
#define GLOBALS_H

#include <pthread.h>
#include <commons/collections/list.h>
#include <commons/log.h>
#include <stdint.h>
#include <semaphore.h> 
#include <stdbool.h>

//Otros
extern t_log* logger;
extern uint32_t id_cpu;
extern uint32_t pid_interrumpido;
extern bool interrupcion_pendiente;
extern uint32_t tam_max_segmento;

// ips y puertos
extern char* ip_kernel_memory;
extern char* puerto_kernel_memory;
extern char* ip_memory_stick;
extern char* puerto_memory_stick;
extern char* ip_kernel_scheduler;
extern char* puerto_kernel_scheduler;

// Sockets 
extern int socket_kernel_scheduler;
extern int socket_kernel_memory;

//Hilos
extern pthread_t hilo_kernel_memory;
extern pthread_t hilo_kernel_scheduler;

extern t_list* lista_data_memory_sticks;

//Mutex
extern pthread_mutex_t mutex_lista_memory_sticks;
extern pthread_mutex_t mutex_interrupcion;
//TODO eliminar esto: extern pthread_mutex_t mutex_acceso_memory_sticks;

//Semaforo
extern sem_t sem_cpu_libre;

#endif