#ifndef ATENDER_KERNEL_MEMORY_H
#define ATENDER_KERNEL_MEMORY_H

#include <utils/cliente.h>
#include <utils/mensajes.h>
#include <stdlib.h>
#include <pthread.h>
#include "manejo_archivo.h"


void* atender_kernel_memory(void*);
void finalizar_swap();


#endif