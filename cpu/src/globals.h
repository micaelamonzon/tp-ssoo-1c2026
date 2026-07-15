#ifndef GLOBALS_H
#define GLOBALS_H

#include <pthread.h>
#include <commons/collections/list.h>
#include <commons/log.h>
#include <stdint.h>
#include <semaphore.h> 
#include <stdbool.h>
#include "manejar_contexto.h"

struct t_contexto_cpu;

//Otros
extern t_log* logger;
extern uint32_t id_cpu;
extern uint32_t pid_interrumpido;
extern bool interrupcion_pendiente;
extern uint16_t tam_max_segmento;
extern char* instruccion_recibida;

//Contexto global compartido entre atender_kernel_memory y ciclo_de_instruccion
extern struct t_contexto_cpu contexto_recibido;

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
extern pthread_mutex_t mutex_contexto;
extern pthread_mutex_t mutex_instruccion;

//Semaforo
extern sem_t sem_cpu_libre;
extern sem_t sem_fetch;
extern sem_t sem_contexto;  //Señaliza que el contexto fue recibido del KM
extern sem_t sem_tam_max;   //Señaliza que se recibió ENVIO_TAM_MAX del Kernel Memory
extern sem_t sem_contexto_actualizado;  //Señaliza que el KM confirmó el ACTUALIZAR_CONTEXTO

#endif