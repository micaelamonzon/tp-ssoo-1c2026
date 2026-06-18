#include "memoria.h"

static pthread_mutex_t mutex_tabla_huecos;
static pthread_mutex_t mutex_tabla_memory_stick;

void inicializar_memoria(){
    lista_memory_sticks = list_create();
    lista_huecos = list_create();
    inicializar_lista_proceso();
    pthread_mutex_init(&mutex_tabla_huecos, NULL);
    pthread_mutex_init(&mutex_tabla_memory_stick, NULL);
}

static int sumar_tamanios(t_list* lista) {
    int total = 0;
    t_list_iterator* iterador = list_iterator_create(lista);
    while (list_iterator_has_next(iterador)) {
        t_hueco* aux = list_iterator_next(iterador);
        total += aux->tamanio;
    }
    list_iterator_destroy(iterador);
    return total;
}

int total_memoria(t_list* lista_memoria) {
    return sumar_tamanios(lista_memoria);
}

int total_memoria_disponible(t_list* lista_huecos) {
    return sumar_tamanios(lista_huecos);
}

void ocupar_hueco(t_hueco* hueco, uint32_t seg_tamano){
    if(hueco->tamanio == seg_tamano){
        //Borrar entrada de la lista con ese hueco
        pthread_mutex_lock(&mutex_tabla_huecos);
        list_remove_element(lista_huecos, hueco);
        pthread_mutex_unlock(&mutex_tabla_huecos);
        free(hueco);
    }
    else {
        pthread_mutex_lock(&mutex_tabla_huecos);
        hueco->tamanio -= seg_tamano;
        hueco->base += seg_tamano;
        pthread_mutex_lock(&mutex_tabla_huecos);
    }   
}

static bool comparador_best(t_hueco* candidato, t_hueco* actual_mejor) {
    return candidato->tamanio < actual_mejor->tamanio;
}

static bool comparador_worst(t_hueco* candidato, t_hueco* actual_mejor) {
    return candidato->tamanio > actual_mejor->tamanio;
}

// Devuelve un hueco libre en base a un tamaño, utilizando el algoritmo de alocación indicado en configuración. Si no encuentra devuelve NULL
t_hueco* seleccionar_hueco(char* allocation_strategy, uint32_t tamano){
    t_hueco* hueco_seleccionado = NULL ;

    if(!(strcmp(allocation_strategy, "BEST"))){
        hueco_seleccionado=buscar_hueco(lista_huecos, tamano, comparador_best);
    }
    else if(!(strcmp(allocation_strategy, "WORST"))){
        hueco_seleccionado=buscar_hueco(lista_huecos, tamano, comparador_worst);
    }
    return hueco_seleccionado;
}

t_hueco* buscar_hueco(t_list* lista_huecos, uint32_t tamano, f_comparador es_mejor) {
    t_hueco* mejor = NULL;
    t_list_iterator* iterador = list_iterator_create(lista_huecos);

    pthread_mutex_lock(&mutex_tabla_huecos);
    while (list_iterator_has_next(iterador)) {
        t_hueco* actual = list_iterator_next(iterador);

        if (actual->tamanio >= tamano) {
            if (mejor == NULL || es_mejor(actual, mejor)) {
                mejor = actual;
            }
        }
    }
    pthread_mutex_unlock(&mutex_tabla_huecos);

    list_iterator_destroy(iterador);

    return mejor;
}

// Libera la memoria a partir de una base y un límite dado, modificando la lista de huecos.
void crear_hueco(uint32_t base, uint32_t limite){

    t_hueco* hueco_anterior = NULL, *hueco_posterior =NULL;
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
    if(!(strcmp(allocation_strategy, "WORST"))){
        evaluar_hueco_mas_grande();
    }
        
        // TODO PROBARLO
    }

void evaluar_hueco_mas_grande(){
    //TODO
    printf("Evaluando hueco más grande... shh es un mockeo");
}
    
t_hueco* encontrar_hueco_libre_en_direccion(uint32_t direccion){
    t_list_iterator* iterador = list_iterator_create(lista_huecos);
    t_hueco* encontrado = NULL;
    while(list_iterator_has_next(iterador) && encontrado ==NULL){
        t_hueco* aux = list_iterator_next(iterador);
        
        if(aux->base >= direccion && (aux->base + aux->tamanio -1)<=direccion){
            encontrado = aux;
        }
    }
    list_iterator_destroy(iterador);
    return encontrado;
}

//TODO
void finalizar_programa(){
    printf("Finalizo el programa wacho.. TODO esto wacho");
}