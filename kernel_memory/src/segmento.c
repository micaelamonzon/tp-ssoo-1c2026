#include "segmento.h"

void crear_segmento(uint32_t pid, uint32_t id, uint32_t tamano, t_hueco* hueco){
    
    t_proceso proceso = buscar_proceso(pid);
    t_segmento* nuevo_segmento = malloc(sizeof(t_segmento));

    nuevo_segmento->id = id;
    nuevo_segmento->base = hueco->base;
    nuevo_segmento->limite = tamano; 
    proceso->tabla_de_segmentos = list_add(nuevo_segmento);

    // Función que acomoda todo
    ocupar_hueco(hueco);

    log_info(logger, "PID: %u - Segmento Creado &u - Tamaño: &u", pid, id, tamano);
}

void eliminar_segmento(uint32_t pid, uint32_t id){
    t_proceso proceso = buscar_proceso(pid);

}