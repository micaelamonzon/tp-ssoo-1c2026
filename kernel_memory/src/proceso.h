#ifndef PROCESO_H_
#define PROCESO_H_

#include <utils/server.h> 
#include <utils/contexto.h>
#include <utils/mensajes.h>
#include "atender_clientes.h"
#include "globales.h"

#include <commons/collections/list.h>

typedef struct{
    uint32_t pid;
    char* path_instrucciones;
    uint32_t tamanio;
} t_proceso_kernel_memory;

/* // TODO void enviar_sig_instruccion(t_ins);
void enviar_contexto_cpu(int socket_cpu);

t_proceso_kernel_memory* crear_proceso(t_paquete *paquete);
void agregar_proceso_lista();
void suspender_proceso(int pid);
void restaurar_proceso(int pid);
*/

t_proceso_kernel_memory* buscar_proceso(int pid);
void buscar_sig_instruccion(t_proceso_kernel_memory* proceso, uint32_t pc, char* instruccion, char* path_instrucciones, int max_longitud_instruccion);
char* leer_instruccion (FILE* codigo, int max_longitud_instruccion);

#endif