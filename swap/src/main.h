#ifndef MAIN_H
#define MAIN_H

#include <utils/cliente.h>
#include <utils/mensajes.h>
#include <stdlib.h>
#include <pthread.h>
#include "atender_kernel_memory.h"

void obtenerConfig();
void conexion_kernel_memory();
void handshake(int);


#endif