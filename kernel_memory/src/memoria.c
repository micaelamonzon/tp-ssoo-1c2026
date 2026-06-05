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
