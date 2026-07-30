#ifndef ATENDER_CLIENTES_H
#define ATENDER_CLIENTES_H

#include "memoria.h"
#include "liberar_kernel_memory.h"  
#include <unistd.h> //para usleep

extern uint instruction_delay;

void* atender_cpu(void * arg);
void* atender_memory_stick(void* arg);
void* identificar_clientes(void*);
void* atender_swap(void*);
void* atender_scheduler(void*);
void enviar_memory_sticks_iniciales(int);
void enviar_nuevo_memory_stick(t_data_memory_stick* ms);
void enviar_tamano_max_segmento(int socket_cliente);

#endif