#ifndef ATENDER_SERVIDORES_H
#define ATENDER_SERVIDORES_H

#include <utils/mensajes.h>
#include <utils/cliente.h>
#include <commons/log.h>
#include <commons/collections/list.h>
#include <stdio.h>
#include "globals.h"
#include "ciclo.h"


typedef struct {
    pthread_t hilo_memory_stick;
    int socket;
    uint32_t tamano;
    uint32_t dir_inicio;  //Dirección física donde inicia el MS en el espacio total de memoria
    char* ip;
    char* puerto;
} t_data_memory_stick;

void conexion_kernel_scheduler();
void conexion_kernel_memory();
int conexion_memory_stick(char* ip, char* puerto);
void handshake(int socket);
void* atender_kernel_memory(void* args);
void agregar_memory_stick(t_data_memory_stick*);
void* atender_memory_stick(void* args);
void* atender_kernel_scheduler(void* args);


#endif