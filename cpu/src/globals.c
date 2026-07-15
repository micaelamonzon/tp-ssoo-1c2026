#include "globals.h"

//Otros
uint32_t pid_interrumpido = 0; //Se puede iniciar en cualquier valor porque el boolean lo protege
bool interrupcion_pendiente = false;
uint16_t tam_max_segmento = 0;
char* instruccion_recibida = NULL;

//Contexto global compartido entre atender_kernel_memory y ciclo_de_instruccion
t_contexto_cpu contexto_recibido;

// ips y puertos
char* ip_kernel_memory;
char* puerto_kernel_memory;
char* ip_memory_stick;
char* puerto_memory_stick;
char* ip_kernel_scheduler;
char* puerto_kernel_scheduler;

// Sockets 
int socket_kernel_scheduler;
int socket_kernel_memory;

//Hilos
pthread_t hilo_kernel_memory;
pthread_t hilo_kernel_scheduler;

t_list* lista_data_memory_sticks;

//Mutex
pthread_mutex_t mutex_lista_memory_sticks;
pthread_mutex_t mutex_interrupcion;
pthread_mutex_t mutex_contexto;
pthread_mutex_t mutex_instruccion;

//Semaforos
sem_t sem_cpu_libre;
sem_t sem_fetch;
sem_t sem_contexto;
sem_t sem_tam_max;
sem_t sem_contexto_actualizado;