#ifndef ACCESO_MEMORIA_H
#define ACCESO_MEMORIA_H

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <utils/mensajes.h>
#include <utils/manejo_sticks.h>
#include <commons/collections/list.h>
#include "globals.h"

typedef enum {
    MEM_LEER,
    MEM_ESCRIBIR
} t_op_memoria;

/*
TODO: No deberían exponerse estas funciones porque son de acceso interno:

bool procesar_acceso_memoria(t_op_memoria, uint32_t, void*, uint32_t);
t_data_memory_stick* buscar_memory_stick(uint32_t);
uint32_t calcular_bytes_a_transferir(t_data_memory_stick*, uint32_t, uint32_t); 
t_paquete* armar_paquete_acceso(t_op_memoria, uint32_t, uint32_t, void*, uint32_t);
t_paquete* enviar_y_recibir_respuesta(t_paquete*, int);
bool respuesta_es_valida(t_op_memoria, t_paquete*);
void aplicar_resultado(t_op_memoria, t_paquete*, void*, uint32_t, uint32_t);

*/
void* leer_de_memoria(uint32_t, uint32_t);
bool escribir_en_memoria(uint32_t, void*, uint32_t);

#endif