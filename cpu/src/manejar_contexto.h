#ifndef MANEJAR_CONTEXTO_H
#define MANEJAR_CONTEXTO_H

#include <stdint.h>
#include <utils/mensajes.h>
#include "registros.h"
#include <utils/contexto.h>
#include "instrucciones.h"
#include "globals.h"
#include <commons/collections/list.h>

typedef enum t_instruccion t_instruccion; //Esto se debe a dependencia circular
typedef struct t_params_io t_params_io;

typedef struct t_contexto_cpu {
    uint32_t pid;
    t_registros_cpu valores;
    t_registro registros[CANT_REGISTROS];
    t_list* tabla_segmentos; //Necesaria para que la MMU traduzca direcciones lógicas
    bool seg_fault; 
} t_contexto_cpu;

t_contexto_cpu contexto_solicitar(uint32_t);
void liberar_tabla_segmentos(t_contexto_cpu*);
void contexto_enviar(t_contexto_cpu*, t_codigo_operacion);
void contexto_enviar_interrupcion(t_contexto_cpu*);
void contexto_enviar_seg_fault(t_contexto_cpu*);
void contexto_enviar_syscall(t_contexto_cpu*, t_instruccion, char**, t_params_io*);
void contexto_actualizar_en_memoria(t_contexto_cpu*);
uint32_t calcular_tamano_instruccion(t_instruccion, char**);
void serializar_instruccion(t_paquete*, t_instruccion, char**, t_contexto_cpu*, t_params_io*);

#endif