#ifndef LIBERAR_KERNEL_MEMORY_H_
#define LIBERAR_KERNEL_MEMORY_

#include <pthread.h>
#include <semaphore.h>
#include "globales.h"
#include "memoria.h"

void liberar_memory_stick(void* arg);
void liberar_data_cpu(t_data_cpu*);
void liberar_lista_cpu();
void liberar_lista_memory_stick();
void finalizar_programa();
void liberar_estructuras_memoria();
void liberar_procesos();




#endif

