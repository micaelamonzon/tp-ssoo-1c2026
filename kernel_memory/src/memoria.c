#include "memoria.h"

static pthread_mutex_t mutex_tabla_huecos;
static pthread_mutex_t mutex_tabla_memory_stick;

void inicializar_memoria(){
    lista_data_memory_sticks = list_create();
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
t_hueco* seleccionar_hueco(uint32_t tamano){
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
        // TODO PROBARLO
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

void compactar(){
    //Chequear q no este compactado ya 
    while(!memoria_esta_compactada()){
    // Se basa en la idea de que todo va para arriba
        //1° Buscamos el hueco con menor base
        //Comparador
        void* base_minima(void* a, void* b) {
        t_hueco* hueco_a = (t_hueco*) a;
        t_hueco* hueco_b = (t_hueco*) b;
        return hueco_a->base <= hueco_b->base ? hueco_a : hueco_b;
        }
        t_hueco* hueco_libre = list_get_minimum(lista_huecos,base_minima);

        //2° Busca segmento que posea la base = hueco->base + tamaño +1. Utiliza un bytemap para ahorrarse buscar dentro de todos los procesos
        uint32_t pid = buscar_pid_mapa_segmento(hueco_libre->base + hueco_libre->tamanio + 1);
        t_proceso_memoria* proceso = buscar_proceso(pid);
        
        t_segmento* seg = buscar_segmento_por_direccion(proceso->tabla_de_segmentos, hueco_libre->base);

        //3° En base a ese segmento lo lee y luego escribe su contenido en la direccion del hueco libre.
    
            void* buffer = leer_de_memoria(seg->base, seg->tamano, lista_data_memory_sticks, &mutex_lista_memory_sticks);
            if(buffer == NULL) {
                log_error(logger, "PID: %u - Error al leer en COPY_MEM", pid);
                //TODO finalizaR?
            }
            log_info(logger, "[COMPACTACIÓN] PID: %u - Acción: LEER - Dirección Física: %u - Valor: %u bytes", proceso->pid, seg->base, seg->tamano);
            
            escribir_en_memoria(hueco_libre->base, buffer, seg->tamano, lista_data_memory_sticks, &mutex_lista_memory_sticks);
            log_info(logger, "[COMPACTACIÓN] PID: %u - Acción: ESCRIBIR - Dirección Física: %u - Valor: %u bytes", proceso->pid, hueco_libre->base, seg->tamano);
            free(buffer);

        //4° Modifico la data del segmento
        seg->base = hueco_libre->base;

        //5° Ocupo Hueco libre
        ocupar_hueco(hueco_libre, seg->tamano);
    }
    
    log_info(logger, "Fin de [COMPACTACION]");
    
    //6° Avisar a KS que termino de compactar
    t_paquete* paquete_fin = crear_paquete(FIN_COMPACTACION);
    enviar_paquete(paquete_fin, socket_kernel_scheduler);

}

bool memoria_esta_compactada(){
    t_hueco* hueco_a_evaluar = list_get(lista_huecos, 0);
    //Si está compactada es porque la lista de huecos == 1, y ese hueco contiene a la direccion final de memoria;
    return list_size(lista_huecos) == 1 && (hueco_a_evaluar->base + hueco_a_evaluar->tamanio == total_memoria(lista_data_memory_sticks)); 
}
t_list* suspension_proceso(uint32_t pid){
    t_proceso_memoria* proceso = buscar_proceso(pid);
    t_list* segmentos_copiados = list_create();
    t_list_iterator* iterador = list_iterator_create(proceso->tabla_de_segmentos);
    
    while(list_iterator_has_next(iterador)){
        t_segmento* aux = list_iterator_next(iterador);
        void* buffer_aux = leer_de_memoria(aux->base, aux->tamanio, lista_data_memory_sticks, &mutex_lista_memory_sticks);
        if(buffer == NULL) {
            log_error(logger, "PID: %u - Error al leer en COPY_MEM", contexto->pid);
        }
        t_segmento_suspendido->segmento->pid= pid;
        t_segmento_suspendido->segmento->id= aux->id;
        t_segmento_suspendido->segmento->tamano= aux->tamano;
        t_segmento_suspendido->buffer=buffer_aux;
        list_add(segmentos_copiados, buffer_aux);
        eliminar_segmento(proceso, aux);
    }
    list_iterator_destroy(iterador);
    return segmentos_copiados;
}
