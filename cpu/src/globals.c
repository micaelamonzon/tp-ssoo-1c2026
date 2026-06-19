#include "globals.h"

//Otros
uint32_t pid_interrumpido = 0; //Se puede iniciar en cualquier valor porque el boolean lo protege
bool interrupcion_pendiente = false;
uint32_t tam_max_segmento = 0;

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
//TODO eliminar esto: pthread_mutex_t mutex_acceso_memory_sticks;

//Semaforo
sem_t sem_cpu_libre;