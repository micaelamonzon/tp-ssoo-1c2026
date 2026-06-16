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
    t_proceso* proceso = buscar_proceso(pid);
    t_segmento* segmento = buscar_segmento(proceso->tabla_de_segmentos, id);
    if(segmento == NULL){
        log_error(logger, "No existe un segmento de ID %u para el proceso %u", id, pid);
    } else {

        list_remove_element(proceso->tabla_de_segmentos, segmento);
        liberar_memoria(segmento->base, segmento->limite);
        free(segmento);

        log_info(logger, "PID: %u- Segmento Eliminado %u ", pid, id);
    }
}

// Busca un segmento en una tabla dada según su id
t_segmento* buscar_segmento (t_list* tabla, uint32_t id){
    
    bool coincide_id(void *segmento)
    {
        t_segmento * s = (t_segmento*)segmento;
        return s->id == id;
    }
    
    t_segmento* segmento_encontrado = list_find(tabla, coincide_id);
    
    return segmento_encontrado;
}

void finalizar_proceso(uint32_t pid){
    t_proceso_memoria* proceso = buscar_proceso(pid);

    // Libero Tabla de Segmentos
    t_list_iterator* iterador = list_iterator_create(proceso->tabla_de_segmentos);
    while(list_iterator_has_next(iterator)) {
        t_segmento* segmento= list_iterator_next(iterator);
    
        liberar_segmento_memoria(segmento->base, segmento->base + segmento->tamanio);
    }

    list_iterator_destroy(iterador);

    list_destroy_and_destroy_elements(proceso->tabla_de_segmentos, free);

    //Libero path 
    free(proceso->path_instrucciones);

    //Libero registros
    free(proceso->registros);

    //Libero proceso en si
    //TODO mutex????
    list_remove_element(lista_procesos,proceso);
    free(proceso);

    log_info(logger, "Finalizó el proceso %u.", pid);
} //TODO probar