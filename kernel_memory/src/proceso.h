#ifndef PROCESO_H_
#define PROCESO_H_

#include <utils/server.h> 
#include <utils/contexto.h>
#include <utils/mensajes.h>
#include <utils/acceso_memoria.h>
#include <pthread.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <commons/string.h>
#include <commons/collections/list.h>
#include "swap.h"
#include "globales.h"


typedef struct{
    uint32_t pid;
    char* path_instrucciones;
    t_registros_cpu* registros;
    t_list* tabla_de_segmentos;
    pthread_mutex_t mutex_proceso;
} t_proceso_memoria;

void inicializar_lista_proceso();
t_proceso_memoria* crear_proceso(t_paquete *paquete);

void inicializar_registros(t_proceso_memoria* proceso);

void agregar_proceso_lista(t_proceso_memoria* proceso);

t_proceso_memoria* buscar_proceso(int pid);
int buscar_indice_proceso(int pid);

char* buscar_sig_instruccion(t_proceso_memoria* proceso, uint32_t pc, int max_longitud_instruccion);
char* leer_instruccion (FILE* codigo, int max_longitud_instruccion);

// Funciones de Suspensión y SWAP
void suspender_proceso(int pid);
//void restaurar_proceso(int pid);
void actualizar_contexto(t_proceso_memoria* proceso, t_paquete* buffer);
uint32_t tamano_buffer_tabla_segmentos(t_proceso_memoria* proceso);
void enviar_escritura_swap(t_segmento* segmento);
unsigned char* tomar_seccion_cadena(int inicio, int final, unsigned char* cadena);
void escribir_bloque_swap(uint32_t nro_bloque, void* contenido, uint32_t tamano);
void enviar_solicitud_desuspension();

#endif