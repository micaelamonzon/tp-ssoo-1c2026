#ifndef CONTEXTO_H_
#define CONTEXTO_H_

#include <stdio.h>
#include <stdlib.h>
#include <utils/mensajes.h>
#include <commons/string.h>
#include <commons/log.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>
#include <commons/config.h>

typedef enum{
    NEW,
    READY,
    EXEC,
    BLOCK,
    SUSP_READY,
    SUSP_BLOCK,
    EXIT_ESTADO
} t_estado;

typedef struct{
    uint32_t pc; //pointer en el archivo de instrucciones
    uint8_t ax,bx,cx,dx;
    uint32_t eax,ebx,ecx,edx,si,di;
} t_registros_cpu;

typedef struct {
    const char* nombre;
    void* direccion;
    size_t tamanio;
} t_registro;

typedef struct {
    uint32_t pid;
    char* path_instrucciones; 
    t_registros_cpu valores;
    //t_tabla_segmentos tabla_segmentos;
}t_contexto_kernel_memory;

// PROCESO
typedef struct{
    uint32_t pid; // ID
    uint32_t prioridad;
    t_registros_cpu registros;
    char* path_instrucciones; 
    t_estado estado;
}t_pcb;

void aniadir_paquete_registros(t_paquete *paquete, t_registros_cpu *registros);
void leer_paquete_registros(t_paquete *paquete, t_registros_cpu *registros);
int tamano_buffer_registros();

#endif