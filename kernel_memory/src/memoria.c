#include "memoria.h"

static pthread_mutex_t mutex_tabla_huecos;
static pthread_mutex_t mutex_tabla_memory_stick;


void inicializar_memoria(){
    lista_memory_sticks = list_create();
    lista_huecos = list_create();
    inicializar_lista_proceso();
    pthread_mutex_init(&mutex_tabla_huecos, NULL);
    pthread_mutex_init(&mutex_tabla_memory_stick, NULL);
    
    //agregar_memory_sticks_tabla(lista_memory_sticks);

}
/*
void agregar_memory_sticks_tabla(lista_memory_sticks){

}*/

int total_memoria(t_list* lista_memoria){
    t_memory_stick* aux;
    t_list_iterator* iterador = list_iterator_create(lista_memoria);
    int memoria_total=0;
    aux = list_iterator_next(iterador);
    while(list_iterator_has_next(iterador)){
        memoria_total += aux->tamanio;
        aux = list_iterator_next(iterador);
    }
    list_iterator_destroy(iterador);
    return memoria_total;
}

int total_memoria_disponible(){
    return total_memoria_disponible(lista_memory_sticks) - total_memoria(lista_huecos);
}

void ocupar_hueco(t_hueco* hueco, uint32_t seg_tamano){
    if(hueco->tamanio = seg_tamano){
        //Borrar entrada de la lista con ese hueco
        list_remove_element(lista_huecos, hueco);
        free(hueco);

    }else {
        hueco->tamanio -= seg_tamano;
        hueco->base += seg_tamano;
    }

    // TODO buscar hueco más grande para ponerlo como variable global
}

// Devuelve un hueco libre en base a un tamaño, utilizando el algoritmo de alocación indicado en configuración. Si no encuentra devuelve NULL
t_hueco* seleccionar_hueco(uint32_t tamano){
    t_hueco* hueco_seleccionado = NULL ;
    if(!(strcmp(allocation_strategy, "BEST"))){
        // TODO Algoritmo Best Fit
        return hueco_seleccionado;

    } else if(!(strcmp(allocation_strategy, "WORST"))) {
        // TODO Algoritmo Worst Fit
        return hueco_seleccionado;

    }

    //TODO : borrar esto kj. Me arrepenti
    /* else {
        return hueco_seleccionado;
        log_error(logger, "El algoritmo [%s] no se pudo reconocer")
    }   */

}

// Libera la memoria a partir de una base y un límite dado, modificando la lista de huecos.
 void liberar_segmento_memoria(uint32_t base, uint32_t limite){

    t_hueco* hueco_anterior = NULL, hueco_posterior =NULL;
    hueco_anterior = encontrar_hueco_libre_en_direccion(base-1);
    hueco_posterior = encontrar_hueco_libre_en_direccion(limite-1);

    if(hueco_anterior && hueco_posterior==NULL){
        hueco_anterior->tamanio = limite - hueco_anterior->base + 1;

    } else if(hueco_anterior==NULL && hueco_posterior){
        hueco_posterior->base = base;

    } else if(hueco_anterior && hueco_posterior){
        hueco_posterior->base = hueco_anterior->base;
        //TODO: checkear si hay que meterle un mutex lol

        list_remove_element(lista_huecos,hueco_anterior);
        free(hueco_anterior);

    } else {
        t_hueco* nuevo_hueco = malloc(sizeof(t_hueco));
        nuevo_hueco->base = base;
        nuevo_hueco->tamanio = limite - base + 1;
        list_add(lista_huecos, nuevo_hueco);
    }
        //TODO
        if(!(strcmp(allocation_strategy, "WORST")){
            evaluar_hueco_mas_grande();
        }
        
        // TODO PROBARLO
    }

    void evaluar_hueco_mas_grande(){
        //TODO
    }
    