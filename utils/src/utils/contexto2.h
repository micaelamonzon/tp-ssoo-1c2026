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
typedef enum t_instruccion t_instruccion;

typedef struct {
    uint32_t pid; 
    t_registros_cpu valores;
    t_registro registros[CANT_REGISTROS];
    
} t_contexto_cpu;

t_contexto_cpu contexto_solicitar(int, uint32_t);
void contexto_enviar_interrupcion(int, t_contexto_cpu*);
void contexto_enviar_syscall(int, t_contexto_cpu*, t_instruccion, char**);
void contexto_actualizar_en_memoria(int, t_contexto_cpu*);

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
    uint32_t pc;
    uint8_t ax,bx,cx,dc;
    uint32_t eax,ebx,ecx,edx,si,di;
} t_registros_cpu;

// PROCESO
typedef struct{
    uint32_t pid; // ID
    uint32_t prioridad;
    t_registros_cpu registros;
    char* path_instrucciones; 
    t_estado estado;
}t_pcb;

void leer_paquete_contexto(t_paquete *paquete, t_pcb *contexto);
void leer_paquete_registros(t_paquete *paquete, t_registros_cpu *registros);
void crear_paquete_contexto(t_paquete *paquete, t_pcb *contexto);
void aniadir_paquete_registros(t_paquete *paquete, t_registros_cpu *registros);

#endif