#include "memoria.h"

void inicializar_memoria(){
    lista_data_memory_sticks = list_create();
    lista_huecos = list_create();
    inicializar_lista_proceso();
    pthread_mutex_init(&mutex_tabla_huecos, NULL);
}

int sumar_tamanios_huecos(t_list* lista, pthread_mutex_t* mutex) {
    int total = 0;

    pthread_mutex_lock(mutex);
    t_list_iterator* iterador = list_iterator_create(lista);
    
    while (list_iterator_has_next(iterador)) {
        t_hueco* aux = list_iterator_next(iterador);
        total += aux->tamanio;
    }

    list_iterator_destroy(iterador);

    pthread_mutex_unlock(mutex);

    return total;
}

int sumar_tamanios_memoria(t_list* lista, pthread_mutex_t* mutex) {
    pthread_mutex_lock(mutex);
    if(!list_is_empty(lista_data_memory_sticks)){
        log_debug(logger, "Hay ya un memory Stick");
        int total = 0;
        t_list_iterator* iterador = list_iterator_create(lista);
        t_data_memory_stick* aux;
        
        while (list_iterator_has_next(iterador)) {
            aux = list_iterator_next(iterador);
            log_debug(logger, "Tamaño encontrado %d", aux->tamano);
            total += aux->tamano;
        }
        

        list_iterator_destroy(iterador); 
        pthread_mutex_unlock(mutex);
        return total;
    }
    else {
        log_debug(logger, "La lista está vacía memory Stick");
        pthread_mutex_unlock(mutex);
        return 0;

    }
    
}

int total_memoria() {
    return sumar_tamanios_memoria(lista_data_memory_sticks, &mutex_lista_memory_sticks);
}


int total_memoria_disponible() {

    pthread_mutex_lock(&mutex_tabla_huecos);
    if(!(list_size(lista_huecos))){
        printf("No hay Huecos disponibles, entonces no hay memoria\n");
        pthread_mutex_unlock(&mutex_tabla_huecos);
        return 0;
    }
    pthread_mutex_unlock(&mutex_tabla_huecos);

    log_debug(logger, "Hay %d huecos disponibles\n", list_size(lista_huecos));
    return sumar_tamanios_huecos(lista_huecos,  &mutex_tabla_huecos);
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
        pthread_mutex_unlock(&mutex_tabla_huecos);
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
    log_debug(logger, "Se busca si existe un hueco anterior que contenga la direccion %d y un hueco posterior con la direccion %d", base-1, limite+1);
    hueco_posterior = encontrar_hueco_libre_en_direccion(limite+1);
    
    if(hueco_anterior && hueco_posterior==NULL){
        log_debug(logger, "Tamaño del hueco encontrado: %d", hueco_anterior->tamanio);

        pthread_mutex_lock(&mutex_tabla_huecos);
        hueco_anterior->tamanio = limite - hueco_anterior->base + 1;
        pthread_mutex_unlock(&mutex_tabla_huecos);

        log_debug(logger, "Se modificó el tamaño del hueco a  %d", hueco_anterior->tamanio);

    } else if(hueco_anterior==NULL && hueco_posterior){
        log_debug(logger, "Base del hueco encontrado %d", hueco_posterior->base);

        pthread_mutex_lock(&mutex_tabla_huecos);
        uint32_t fin_hueco_posterior = hueco_posterior->base + hueco_posterior->tamanio;
        hueco_posterior->tamanio = fin_hueco_posterior - base;
        hueco_posterior->base = base;
        pthread_mutex_unlock(&mutex_tabla_huecos);

        log_debug(logger, "Se modificó el hueco a base=%d tamanio=%d", hueco_posterior->base, hueco_posterior->tamanio);

    } else if(hueco_anterior && hueco_posterior){
        log_debug(logger, "Base del hueco posterior encontrado %d", hueco_posterior->base);
        log_debug(logger, "Base del hueco anterior encontrado %d", hueco_anterior->base);
        
        pthread_mutex_lock(&mutex_tabla_huecos);
        uint32_t fin_hueco_posterior = hueco_posterior->base + hueco_posterior->tamanio;
        hueco_posterior->tamanio = fin_hueco_posterior - hueco_anterior->base;
        hueco_posterior->base = hueco_anterior->base;
        list_remove_element(lista_huecos, hueco_anterior);
        pthread_mutex_unlock(&mutex_tabla_huecos);

        log_debug(logger, "Se fusionaron hueco anterior y posterior. Nueva base: %d, Nuevo tamaño: %d", hueco_posterior->base, hueco_posterior->tamanio);
        
        free(hueco_anterior);

    } else {
        t_hueco* nuevo_hueco = malloc(sizeof(t_hueco));
        nuevo_hueco->base = base;
        nuevo_hueco->tamanio = limite - base + 1;

        log_debug(logger, "Se crea hueco libre con base <%d> y tamaño %d.", nuevo_hueco->base, nuevo_hueco->tamanio);
        
        pthread_mutex_lock(&mutex_tabla_huecos);
        list_add(lista_huecos, nuevo_hueco);
        pthread_mutex_unlock(&mutex_tabla_huecos);
    } 
}

void crear_hueco_proceso_suspendido(uint32_t pid){
    t_proceso_memoria* proceso = buscar_proceso(pid);
    if (proceso == NULL) return; // Por si hay condición de carrera

    pthread_mutex_lock(&proceso->mutex_proceso);

    t_list_iterator* iterador = list_iterator_create(proceso->tabla_de_segmentos);
    while (list_iterator_has_next(iterador)) {
        t_segmento* aux = list_iterator_next(iterador);
        crear_hueco(aux->base, aux->base + aux->tamano - 1);
    }
    list_iterator_destroy(iterador); 

    pthread_mutex_unlock(&proceso->mutex_proceso);

    log_debug(logger, "Se crearon un huecos porque se suspende un proceso");
}

t_hueco* encontrar_hueco_libre_en_direccion(uint32_t direccion){
    t_hueco* encontrado = NULL;

    pthread_mutex_lock(&mutex_tabla_huecos);

    if(list_is_empty(lista_huecos)){
        pthread_mutex_unlock(&mutex_tabla_huecos);
        return encontrado;
    } else {
        t_list_iterator* iterador = list_iterator_create(lista_huecos);
        
        while(list_iterator_has_next(iterador) && encontrado ==NULL){
            t_hueco* aux = list_iterator_next(iterador);

            if( direccion >= aux->base && direccion <= (aux->base + aux->tamanio -1)){
                encontrado = aux;
            }
        }

        list_iterator_destroy(iterador);

        if(encontrado){
            log_info(logger, "Se encontró un hueco de base %d y tamaño %d", encontrado->base, encontrado->tamanio);
        } else {
            log_info(logger, "No se encontró hueco");
        }
        
        pthread_mutex_unlock(&mutex_tabla_huecos);

        return encontrado;
    }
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

        uint32_t direccion_siguiente = hueco_libre->base + hueco_libre->tamanio;

        //1.5° Si el hueco quedó pegado a otro hueco (por el corrimiento de compactaciones
        //previas), los fusiono en uno solo y reintento esta vuelta del while.
        t_hueco* hueco_adyacente = encontrar_hueco_libre_en_direccion(direccion_siguiente);
        if (hueco_adyacente != NULL && hueco_adyacente != hueco_libre) {
            pthread_mutex_lock(&mutex_tabla_huecos);
            hueco_libre->tamanio += hueco_adyacente->tamanio;
            list_remove_element(lista_huecos, hueco_adyacente);
            pthread_mutex_unlock(&mutex_tabla_huecos);
            free(hueco_adyacente);
            continue;
        }

        //2° Busca segmento que posea la base = hueco->base + tamaño. Utiliza un bytemap para ahorrarse buscar dentro de todos los procesos
        int32_t pid = buscar_pid_mapa_segmento(direccion_siguiente);

        if (pid == -1) {
            log_error(logger, "No se encontró segmento contiguo al hueco de base %u (dirección %u) durante la compactación", hueco_libre->base, direccion_siguiente);
            break;
        }

        t_proceso_memoria* proceso = buscar_proceso((uint32_t)pid);
        if (proceso == NULL) {
            log_error(logger, "PID %d no encontrado al compactar", pid);
            break;
        }

        t_segmento* seg = buscar_segmento_por_direccion(proceso->tabla_de_segmentos, direccion_siguiente);
        if (seg == NULL) {
            log_error(logger, "No se encontró el segmento en la dirección %u dentro del proceso %d al compactar", hueco_libre->base, pid);
            break;
        }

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

        //4° Actualizo el mapa de segmentos con la nueva ubicación (antes de pisar seg->base)
        eliminar_mapa_segmentos(seg->base);
        agregar_mapa_segmentos(proceso->pid, seg->id, seg->tamano, hueco_libre->base);

        //5° Modifico la data del segmento
        seg->base = hueco_libre->base;

        //6° Desplazo el hueco: la memoria libre total no cambia durante la
        //   compactación, sólo se corre hacia adelante para "tragarse" el
        //   espacio que ocupaba el segmento movido.
        pthread_mutex_lock(&mutex_tabla_huecos);
        hueco_libre->base += seg->tamano;
        pthread_mutex_unlock(&mutex_tabla_huecos);
    }
    sleep(compaction_delay);
    log_info(logger, "Fin de [COMPACTACION]");

    //6° Avisar a KS que termino de compactar
    t_paquete* paquete_fin = crear_paquete(FIN_COMPACTACION);
    enviar_paquete(paquete_fin, socket_kernel_scheduler);

    //7° Avisar que ya se compactó y puede haber memoria disponible para reintentar
    enviar_solicitud_desuspension();

}

bool memoria_esta_compactada(){
    t_hueco* hueco_a_evaluar = list_get(lista_huecos, 0);
    //Si está compactada es porque la lista de huecos == 1, y ese hueco contiene a la direccion final de memoria;
    return list_size(lista_huecos) == 1 && (hueco_a_evaluar->base + hueco_a_evaluar->tamanio == total_memoria(lista_data_memory_sticks)); 
}
/*
void restaurar_proceso(int pid){
    t_proceso_memoria* proceso_desusp = buscar_proceso(pid);
    if(proceso_desusp){
        pthread_mutex_lock(&proceso_desusp->mutex_proceso);

        t_list_iterator* iterador = list_iterator_create(proceso_desusp->tabla_de_segmentos);
        while (list_iterator_has_next(iterador)){
            t_segmento* segmento = list_iterator_next(iterador);
            restaurar_de_swap(pid, segmento);
        }

        list_iterator_destroy(iterador);

        pthread_mutex_unlock(&proceso_desusp->mutex_proceso);

        log_info(logger, "Se desuspendió el proceso correctamente"); 
    }

}




void restaurar_de_swap(uint32_t pid, t_segmento* segmento){
    if(segmento->ubicacion == SWAP){
        char* contenido = malloc(segmento->tamano + 1);
        // Cuántos bloques voy a leer
        int bloques_necesarios = segmento->tamano / tamano_bloque_swap;

        if( segmento->tamano % tamano_bloque_swap ){ // Si el resto no es cero se escribe un bloque más 
            bloques_necesarios++;
        }

        char* contenido_aux; 
        for(int i = 0 ; i < bloques_necesarios; i++){
            contenido_aux = leer_bloque_swap(segmento->base + i); // para poder liberarlo despues
            contenido = strcpy( (contenido + (tamano_bloque_swap*i)) , contenido_aux);
            free(contenido_aux);
            
        }

        liberar_bit_map(segmento->base, bloques_necesarios);

        // Ahora si lo puedo alocar porque no necesito saber más en qué bloque están las cosas porque ya lo tengo
        alocar_segmento(pid , segmento);

        escribir_en_memoria(segmento->base, contenido, segmento->tamano, lista_data_memory_sticks, &mutex_lista_memory_sticks);

        free(contenido);
    }
} 

void restaurar_de_swap(uint32_t pid, t_segmento* segmento){
    if(segmento->ubicacion == SWAP){
        // Reservamos el tamaño total del segmento
        void* contenido = malloc(segmento->tamano);
        if(!contenido) return;

        // Cuántos bloques voy a leer
        int bloques_necesarios = segmento->tamano / tamano_bloque_swap;
        if(segmento->tamano % tamano_bloque_swap){ 
            bloques_necesarios++;
        }

        for(int i = 0 ; i < bloques_necesarios; i++){
            unsigned char* contenido_aux = leer_bloque_swap(segmento->base + i); 
            if(contenido_aux != NULL){
                // Calculamos cuántos bytes copiar en este bloque (cuidado con el último bloque)
                uint32_t bytes_a_copiar = tamano_bloque_swap;
                if(i == bloques_necesarios - 1 && (segmento->tamano % tamano_bloque_swap != 0)){
                    bytes_a_copiar = segmento->tamano % tamano_bloque_swap;
                }

                // USAR memcpy en lugar de strcpy y no reasignar la variable contenido:
                memcpy(contenido + (tamano_bloque_swap * i), contenido_aux, bytes_a_copiar);
                
                free(contenido_aux);
            }
        }

        liberar_bit_map(segmento->base, bloques_necesarios);

        if(alocar_segmento(pid, segmento)){
            // Ahora 'contenido' apunta correctamente al inicio del bloque completo inicializado
            escribir_en_memoria(segmento->base, contenido, segmento->tamano, lista_data_memory_sticks, &mutex_lista_memory_sticks);
        }
        free(contenido);
    } else {
        log_debug(logger, "El segmento ya estaba en MEMORIA");
    }
}
*/


bool restaurar_proceso(int pid) {
    t_proceso_memoria* proceso_desusp = buscar_proceso(pid);
    if (!proceso_desusp) return false;

    pthread_mutex_lock(&proceso_desusp->mutex_proceso);

    // 1. Calcular tamaño total del proceso
    uint32_t tamano_total = 0;
    t_list_iterator* it = list_iterator_create(proceso_desusp->tabla_de_segmentos);
    while (list_iterator_has_next(it)) {
        t_segmento* seg = list_iterator_next(it);
        tamano_total += seg->tamano;
    }
    list_iterator_destroy(it);

    // 2. Buscar UN hueco contiguo para el total
    t_hueco* hueco = seleccionar_hueco(tamano_total);

    if (!hueco) {
    if (total_memoria_disponible() >= tamano_total) {
        // fragmentado: hay espacio total, pero no contiguo -> compactar
        t_paquete* p = crear_paquete(DESALOJAR_PROCESOS);
        enviar_paquete(p, socket_kernel_scheduler);
        log_info(logger, "PID %d: memoria fragmentada (%u bytes requeridos), se solicita compactación", pid, tamano_total);
    } else {
        log_info(logger, "PID %d: memoria insuficiente (%u bytes requeridos), se reintentará luego", pid, tamano_total);
    }
    pthread_mutex_unlock(&proceso_desusp->mutex_proceso);
    return false;
    }

    // 3. Ya sabemos que entra completo -> ejecutar la restauración real
    uint32_t base_actual = hueco->base;
    ocupar_hueco(hueco, tamano_total);   // reservar el hueco entero de una

    it = list_iterator_create(proceso_desusp->tabla_de_segmentos);
    while (list_iterator_has_next(it)) {
        t_segmento* seg = list_iterator_next(it);
        restaurar_de_swap(pid, seg, base_actual);
        base_actual += seg->tamano;
    }
    list_iterator_destroy(it);

    pthread_mutex_unlock(&proceso_desusp->mutex_proceso);
    log_info(logger, "Se desuspendió el proceso correctamente");
    return true;
}

void restaurar_de_swap(uint32_t pid, t_segmento* segmento, uint32_t base_destino) {
    if (segmento->ubicacion != SWAP) {
        log_debug(logger, "El segmento ya estaba en MEMORIA");
        return;
    }

    void* contenido = malloc(segmento->tamano);
    if (!contenido) return;

    int bloques_necesarios = segmento->tamano / tamano_bloque_swap;
    if (segmento->tamano % tamano_bloque_swap) bloques_necesarios++;

    for (int i = 0; i < bloques_necesarios; i++) {
        unsigned char* bloque = leer_bloque_swap(segmento->base + i);
        if (bloque != NULL) {
            uint32_t bytes_a_copiar = tamano_bloque_swap;
            if (i == bloques_necesarios - 1 && (segmento->tamano % tamano_bloque_swap != 0)) {
                bytes_a_copiar = segmento->tamano % tamano_bloque_swap;
            }
            memcpy((char*)contenido + tamano_bloque_swap * i, bloque, bytes_a_copiar);
            free(bloque);
        }
    }

    liberar_bit_map(segmento->base, bloques_necesarios);

    segmento->base = base_destino;
    segmento->ubicacion = MEMORIA;
    agregar_mapa_segmentos(pid, segmento->id, segmento->tamano, base_destino);

    escribir_en_memoria(base_destino, contenido, segmento->tamano, lista_data_memory_sticks, &mutex_lista_memory_sticks);
    free(contenido);
}

bool alocar_segmento(uint32_t pid, t_segmento* segmento){
    t_hueco* hueco_disponible = seleccionar_hueco(segmento->tamano);

    if(!hueco_disponible){ // envia pedido de desalojo para compactar si no hay hueco
        t_paquete* nuevo_paquete = crear_paquete(DESALOJAR_PROCESOS);
        enviar_paquete(nuevo_paquete, socket_kernel_scheduler_notif);
        log_info(logger, "Es necesario compactar, se envia pedido de desalojo de los procesos");
        return false;
        //TODO: ver que hacer
    }

    //Lo ocupa si hay
    ocupar_hueco(hueco_disponible, segmento->tamano);
    segmento->ubicacion = MEMORIA;
    segmento->base = hueco_disponible->base;

    //mod mapa segmentos
    agregar_mapa_segmentos(pid, segmento->id, segmento->tamano, hueco_disponible->base);

    log_info(logger, "PID: %u - Segmento Restaurado %u - Tamaño: %u", pid, segmento->id, segmento->tamano);
    return true;
}

unsigned char* leer_bloque_swap(uint32_t nro_bloque){

    pthread_mutex_lock(&mutex_socket_swap);

    t_paquete* a_enviar = crear_paquete(LEER_SWAP);

    a_enviar->buffer= crear_buffer(sizeof(uint32_t)); // Nro bloque

    anadir_a_buffer(a_enviar->buffer, &nro_bloque,sizeof(uint32_t));

    enviar_paquete(a_enviar, socket_swap);

    unsigned char* contenido; 
    uint32_t bloque_confirmacion;
    t_paquete* lectura = recibir_paquete(socket_swap);

    pthread_mutex_unlock(&mutex_socket_swap);

    if(lectura->codigo_operacion == RESP_LEER_SWAP){
        leer_buffer(lectura->buffer, &bloque_confirmacion, sizeof(uint32_t));
        contenido = (unsigned char*) leer_buffer_string(lectura->buffer);

        liberar_paquete(lectura);
    } else { 
        log_error(logger, "Hubo un Error en la lectura del SWAP");
        liberar_paquete(lectura);
        return NULL;
    }
    

    return contenido;
}
