#ifndef GLOBALES_H
#define GLOBALES_H

#include <stdint.h>

// Archivo .bin
extern FILE* archivo;

//Config
t_config* config;
extern char* file_path;
extern uint32_t file_size;
extern uint32_t file_block_size;
extern t_log* logger;
extern t_log_level log_level;

//Puertos Sockets
extern char* ip_kernel_memory;
extern char* puerto_kernel_memory;
extern int socket_kernel_memory;

//Hilo para atender servidor
extern pthread_t hilo_kernel_memory;

#endif