#include "segmento.h"

void crear_segmento(uint32_t pid, uint32_t id, uint32_t tamano, uint32_t base){
    t_segmento* nuevo_segmento = malloc(sizeof(t_segmento));
    nuevo_segmento->id = id;
    nuevo_segmento->ubicacion= MEMORIA; 
    nuevo_segmento->tamano = tamano; 
    nuevo_segmento->base = base;
    t_proceso_memoria* proceso= buscar_proceso(pid);

    pthread_mutex_lock(&proceso->mutex_proceso);
    list_add(proceso->tabla_de_segmentos,nuevo_segmento);
    pthread_mutex_unlock(&proceso->mutex_proceso);

    log_info(logger, "PID: %u - Segmento Creado %u - Tamaño: %u", pid, id, tamano);
    return;
}

void eliminar_segmento(t_segmento* segmento){
    int id = segmento->id;
    free(segmento);

    log_info(logger, "Segmento Eliminado %u ", id );

}

void eliminar_segmento_individual(t_proceso_memoria* proceso, t_segmento* segmento){
    int id = segmento->id;
    int pid = proceso->pid;

    pthread_mutex_lock(&proceso->mutex_proceso);
    list_remove_element(proceso->tabla_de_segmentos, segmento);
    pthread_mutex_unlock(&proceso->mutex_proceso);

    free(segmento);

    log_info(logger, "PID: %u- Segmento Eliminado %u \n", pid, id );
}


// Busca un segmento en una tabla dada según su id
t_segmento* buscar_segmento (t_list* tabla, pthread_mutex_t* mutex, uint32_t id){
    
    bool coincide_id(void *segmento)
    {
        t_segmento * s = (t_segmento*)segmento;
        return s->id == id;
    }
    
    pthread_mutex_lock(mutex);
    t_segmento* segmento_encontrado = list_find(tabla, coincide_id);
    pthread_mutex_unlock(mutex);

    return segmento_encontrado;
}

//Busca un segmento dentro de una tabla de segmentos dada una direccion en memoria
t_segmento* buscar_segmento_por_direccion(t_list* tabla_de_segmentos, uint32_t direccion){
    bool tiene_direccion(void *segmento)
    {
        t_segmento * s = (t_segmento*)segmento;
        return s->base >= direccion && (s->base + s->tamano -1) <= direccion;
    }
    
    t_segmento* segmento_encontrado = list_find(tabla_de_segmentos, tiene_direccion);
    
    return segmento_encontrado;
}

void finalizar_proceso(void* ptr){

    t_proceso_memoria* proceso = (t_proceso_memoria*) ptr;
    uint32_t pid = proceso->pid; // Guardo el pid ANTES de liberar nada

    pthread_mutex_lock(&proceso->mutex_proceso);

    list_destroy_and_destroy_elements(proceso->tabla_de_segmentos, free);


    //Libero path
    free(proceso->path_instrucciones);

    //Libero registros
    free(proceso->registros);

    pthread_mutex_unlock(&proceso->mutex_proceso);
    
    pthread_mutex_destroy(&proceso->mutex_proceso);

    //Libero proceso en si
    free(proceso);

    log_info(logger, "Finalizó el proceso %u.", pid); // uso la variable local, no proceso->pid
}



