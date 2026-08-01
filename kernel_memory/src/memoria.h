#ifndef MEMORY_H_
#define MEMORY_H_

#include "segmento.h"
#include <utils/acceso_memoria.h>
#include "mapa_segmentos.h"
 
typedef struct{
    uint32_t pid;
    //t_direccion_fisica direccion_fisica;
    //uint32_t bytes_a_l;
} t_mensaje_memoria;

typedef struct {
    uint32_t base;      // direccion donde empieza el hueco
    uint32_t tamanio;   // cuantos bytes libres hay
} t_hueco;

/*
typedef struct {
    uint32_t id; //nro de id del stick
    uint32_t tamanio;   // tamaño en bytes
} t_memory_stick; */

typedef bool (*f_comparador)(t_hueco*, t_hueco*);

int total_memoria();
int total_memoria_disponible();
void inicializar_memoria();

void ocupar_hueco(t_hueco* hueco, uint32_t seg_tamano);
t_hueco* seleccionar_hueco(uint32_t tamano);
t_hueco* buscar_hueco(t_list* lista_huecos, uint32_t tamano, f_comparador es_mejor);
t_hueco* encontrar_hueco_libre_en_direccion(uint32_t direccion);
void crear_hueco(uint32_t base, uint32_t limite);
void crear_hueco_proceso_suspendido(uint32_t pid);
void finalizar_programa();
void compactar();
bool memoria_esta_compactada();
int sumar_tamanios_huecos(t_list* lista, pthread_mutex_t* mutex);
int sumar_tamanios_memoria(t_list* lista, pthread_mutex_t* mutex);

// Desuspension de Procesos
bool restaurar_proceso(int pid);
void restaurar_de_swap(uint32_t pid, t_segmento* segmento, uint32_t base_destino);
bool alocar_segmento(uint32_t pid, t_segmento* segmento);
unsigned char* leer_bloque_swap(uint32_t nro_bloque);


#endif
