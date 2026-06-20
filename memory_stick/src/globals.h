#ifndef GLOBALS_H
#define GLOBALS_H

#include <commons/log.h>

extern t_log* logger;
extern t_log_level log_level;
extern void* espacio_reservado;
extern int memory_delay;
extern int32_t tamanio_memoria;
extern int socket_kernel_memory;

#endif