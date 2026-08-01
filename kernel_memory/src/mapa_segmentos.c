#include "mapa_segmentos.h"

void inicializar_mapa_segmentos(){
    lista_mapa_segmento = list_create();
    pthread_mutex_init(&mutex_mapa_segmentos, NULL);
}

static bool comparar_por_base(void *seg1, void *seg2) {
    return ((t_mapa_segmento *)seg1)->base < ((t_mapa_segmento *)seg2)->base;
}

static int buscar_mapa_segmento(uint32_t base){
    t_list_iterator* iterador = list_iterator_create(lista_mapa_segmento);
    t_mapa_segmento *seg=NULL;

    pthread_mutex_lock(&mutex_mapa_segmentos);
    while(list_iterator_has_next(iterador)){
        seg = list_iterator_next(iterador);
        if (seg->base ==base){
            int index = list_iterator_index(iterador);
            pthread_mutex_unlock(&mutex_mapa_segmentos);
            
            list_iterator_destroy(iterador);
            return index;
        }
    }
    pthread_mutex_unlock(&mutex_mapa_segmentos);

    list_iterator_destroy(iterador);
    return -1;
}

void modificar_mapa_segmentos(uint32_t pid, uint8_t id, uint32_t base){
    int index= buscar_mapa_segmento(base);
    if (index==-1){
        log_error(logger, "no se encontro el segmento %u en mapa segmento para modificar su base",id);
        return;
    }
    pthread_mutex_lock(&mutex_mapa_segmentos);
    t_mapa_segmento* seg= list_get(lista_mapa_segmento, index);
    seg->base = base;
    pthread_mutex_unlock(&mutex_mapa_segmentos);

}
void agregar_mapa_segmentos(uint32_t pid, uint8_t id, uint32_t tamanio, uint32_t base){
    t_mapa_segmento *seg= malloc(sizeof(t_mapa_segmento));
    seg->pid=pid;
    seg->id=id;
    seg->tamanio=tamanio;
    seg->base=base;
    pthread_mutex_lock(&mutex_mapa_segmentos);
    list_add_sorted(lista_mapa_segmento, seg, comparar_por_base);
    pthread_mutex_unlock(&mutex_mapa_segmentos);
}

void eliminar_mapa_segmentos(uint32_t base){
    int index= buscar_mapa_segmento(base);

    if (index==-1){
        log_error(logger, "no se encontro el segmento con base %u en mapa segmento para eliminarlo", base);
        return;
    }

    pthread_mutex_lock(&mutex_mapa_segmentos);
    t_mapa_segmento *seg=list_remove(lista_mapa_segmento, index);
    pthread_mutex_unlock(&mutex_mapa_segmentos);

    free(seg);
}

void eliminar_mapa_segmentos_proceso(uint32_t pid){

    pthread_mutex_lock(&mutex_mapa_segmentos);
    
    t_list_iterator* iterador = list_iterator_create(lista_mapa_segmento);
    t_mapa_segmento *seg=NULL;

    while(list_iterator_has_next(iterador)){
        seg = list_iterator_next(iterador);
        if (seg->pid ==pid){
            list_iterator_remove(iterador);
            free(seg);
        }
    }

    list_iterator_destroy(iterador);

    pthread_mutex_unlock(&mutex_mapa_segmentos);
}

int buscar_pid_mapa_segmento(uint32_t base){
    int index = buscar_mapa_segmento(base);
    if (index==-1){
        log_error(logger, "no se encontro el segmento con base %u en mapa segmento", base);
        return -1;
    }
    pthread_mutex_lock(&mutex_mapa_segmentos);
    t_mapa_segmento *seg = list_get(lista_mapa_segmento, index);
    pthread_mutex_unlock(&mutex_mapa_segmentos);
    return seg->pid;
}
