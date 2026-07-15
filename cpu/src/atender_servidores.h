#ifndef ATENDER_SERVIDORES_H
#define ATENDER_SERVIDORES_H

#include <utils/mensajes.h>
#include <utils/cliente.h>
#include <commons/log.h>
#include <commons/collections/list.h>
#include <stdio.h>
#include "globals.h"
#include "ciclo.h"
#include <utils/acceso_memoria.h>

void conexion_kernel_scheduler();
void conexion_kernel_memory();
int conexion_memory_stick(char* ip, char* puerto);
void handshake(int socket);
void* atender_kernel_memory(void* args);
void* atender_memory_stick(void* args);
void* atender_kernel_scheduler(void* args);


#endif