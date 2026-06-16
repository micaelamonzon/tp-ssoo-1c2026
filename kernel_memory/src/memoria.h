#ifndef MEMORY_H_
#define MEMORY_H_

#include <utils/server.h> 
#include <utils/contexto.h>
#include <utils/mensajes.h>
#include <commons/collections/list.h>
#include "atender_clientes.h"
#include "globales.h"
#include "proceso.h"

typedef struct{
    uint32_t pid;
    //t_direccion_fisica direccion_fisica;
    //uint32_t bytes_a_l;
} t_mensaje_memoria;

typedef struct {
    uint32_t base;      // direccion donde empieza el hueco
    uint32_t tamanio;   // cuantos bytes libres hay
} t_hueco;

typedef struct {
    int id; //nro de id del stick
    int tamanio;   // tamaño en bytes
} t_memory_stick;


int total_memoria(t_list* lista_memoria);
void inicializar_memoria();

int total_memoria_disponible();
void ocupar_hueco(t_hueco*,uint32_t);
t_hueco* seleccionar_hueco(uint32_t tamano);
void liberar_segmento_memoria(uint32_t base, uint32_t limite);
void evaluar_hueco_mas_grande();
//void asignar_memoria(t_proceso_memoria* proceso);

#endif