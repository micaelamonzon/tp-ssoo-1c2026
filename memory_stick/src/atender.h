#ifndef ATENDER_H
#define ATENDER_H

#include <utils/mensajes.h>
#include <utils/cliente.h>
#include <commons/log.h>
#include <pthread.h>
#include <string.h>
#include "globals.h"
#include "memoria.h"

void* atender_kernel_memory(void* args);
void* atender_cpu(void* args);

#endif