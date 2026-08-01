#include "acceso_memoria.h"

//Administración de la lista de memory sticks

void agregar_memory_stick(t_data_memory_stick* nuevo_ms, t_list* lista_data_memory_sticks, pthread_mutex_t* mutex_lista) {
    
    pthread_mutex_lock(mutex_lista);

    uint32_t dir_inicio = 0;
    for(int i = 0; i < list_size(lista_data_memory_sticks); i++) {
        t_data_memory_stick* ms = list_get(lista_data_memory_sticks, i);
        dir_inicio += ms->tamano;
    }
    nuevo_ms->dir_inicio = dir_inicio;

    pthread_mutex_init(&(nuevo_ms->mutex_acceso_memory_stick), NULL);
    
    sem_init(&(nuevo_ms->sem_respuesta), 0, 0);
    
    nuevo_ms->respuesta_pendiente = NULL;
    nuevo_ms->conectado = true;

    list_add(lista_data_memory_sticks, nuevo_ms);

    pthread_mutex_unlock(mutex_lista);
}

t_data_memory_stick* obtener_memory_stick(uint32_t dir_fisica, t_list* lista_data_memory_sticks) {
    t_data_memory_stick* resultado = NULL;
    for(int i = 0; i < list_size(lista_data_memory_sticks); i++) {
        t_data_memory_stick* ms = list_get(lista_data_memory_sticks, i);
        if(dir_fisica >= ms->dir_inicio && dir_fisica < ms->dir_inicio + ms->tamano) {
            resultado = ms;
            break;
        }
    }
    return resultado;
}

//Acceso a la memoria distribuida en los memory sticks

static uint32_t calcular_bytes_a_transferir(t_data_memory_stick* memory_stick, uint32_t dir_actual, uint32_t bytes_restantes) {
    uint32_t fin_stick = memory_stick->dir_inicio + memory_stick->tamano;
    uint32_t bytes_disponibles_en_stick = fin_stick - dir_actual;
    return (bytes_restantes < bytes_disponibles_en_stick) ? bytes_restantes : bytes_disponibles_en_stick;
}

static t_paquete* armar_paquete_acceso(t_op_memoria op, uint32_t dir_en_stick, uint32_t bytes_a_transferir, void* buffer_datos, uint32_t offset) {
    t_paquete* paquete;

    if(op == MEM_LEER) {
        paquete = crear_paquete(LEER_MEM);
        paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
        anadir_a_buffer(paquete->buffer, &dir_en_stick, sizeof(uint32_t));
        anadir_a_buffer(paquete->buffer, &bytes_a_transferir, sizeof(uint32_t));
    }
    else { // MEM_ESCRIBIR
        paquete = crear_paquete(ESCRIBIR_MEM);
        paquete->buffer = crear_buffer(sizeof(uint32_t) * 2 + bytes_a_transferir);
        anadir_a_buffer(paquete->buffer, &dir_en_stick, sizeof(uint32_t));
        anadir_a_buffer(paquete->buffer, &bytes_a_transferir, sizeof(uint32_t));
        anadir_a_buffer(paquete->buffer, (uint8_t*)buffer_datos + offset, bytes_a_transferir);
    }

    return paquete;
}

static t_paquete* enviar_y_recibir_respuesta(t_paquete* paquete, t_data_memory_stick* memory_stick) {
    pthread_mutex_lock(&memory_stick->mutex_acceso_memory_stick);

    if (!memory_stick->conectado) {
        pthread_mutex_unlock(&memory_stick->mutex_acceso_memory_stick);
        liberar_paquete(paquete);
        return NULL;
    }

    enviar_paquete(paquete, memory_stick->socket);
    pthread_mutex_unlock(&memory_stick->mutex_acceso_memory_stick);
    
    sem_wait(&memory_stick->sem_respuesta);
    t_paquete* respuesta = memory_stick->respuesta_pendiente;
    memory_stick->respuesta_pendiente = NULL;

    
    return respuesta;
}

static bool respuesta_es_valida(t_op_memoria op, t_paquete* respuesta) {
    if(respuesta == NULL) return false;
    uint32_t cod_esperado = (op == MEM_LEER) ? LEER_MEM_OK : ESCRIBIR_MEM_OK;
    return respuesta->codigo_operacion == cod_esperado;
}

static void aplicar_resultado(t_op_memoria op, t_paquete* respuesta, void* buffer_datos, uint32_t offset, uint32_t bytes_a_transferir) {
    if(op == MEM_LEER) {
        leer_buffer(respuesta->buffer, (uint8_t*)buffer_datos + offset, bytes_a_transferir);
    }
}

static bool procesar_acceso_memoria(t_op_memoria op, uint32_t dir_fisica, void* buffer_datos, uint32_t tamano, t_list* lista, pthread_mutex_t* mutex_lista) {
    //Obtiene la lista de sticks involucrados en el rango [dir_fisica, dir_fisica+tamano)
    t_list* segmentos = obtener_memory_sticks_segmento(dir_fisica, tamano, lista, mutex_lista);
    if(segmentos == NULL) return false;

    bool exito = true;
    for(int i = 0; i < list_size(segmentos) && exito; i++) {
        t_segmento_en_stick* seg = list_get(segmentos, i);

        //Calcula el desplazamiento dentro del buffer total para esta porción
        uint32_t offset = seg->dir_original - dir_fisica;

        //Arma el paquete con la porción correspondiente del buffer (lectura o escritura)
        t_paquete* paquete = armar_paquete_acceso(op, seg->dir_en_stick, seg->tamano, buffer_datos, offset);

        //Envía la request al stick y espera la respuesta
        t_paquete* respuesta = enviar_y_recibir_respuesta(paquete, seg->memory_stick);

        //Verifica que la respuesta sea válida según la operación realizada
        if(!respuesta_es_valida(op, respuesta)) {
            log_error(logger, "Respuesta inválida (op=%d, dir_en_stick=%u)", op, seg->dir_en_stick);
            if(respuesta) liberar_paquete(respuesta);
            exito = false;
        } 
        else {
            //En caso de lectura, copia los bytes recibidos en la posición correcta del buffer final
            aplicar_resultado(op, respuesta, buffer_datos, offset, seg->tamano);
            liberar_paquete(respuesta);
            printf("Se recibió correctamente la información de memory stick");
        }
    }

    //Libera la lista de segmentos generada por obtener_memory_sticks_segmento
    list_destroy_and_destroy_elements(segmentos, free);
    return exito;
}

void* leer_de_memoria(uint32_t dir_fisica, uint32_t tamano, t_list* lista, pthread_mutex_t* mutex_lista) {
    void* resultado = malloc(tamano);
    if(resultado == NULL) {
        printf("Leer de memoria: malloc falló para %u bytes", tamano);
        log_error(logger, "Leer de memoria: malloc falló para %u bytes", tamano);
        return NULL;
    }

    if(!procesar_acceso_memoria(MEM_LEER, dir_fisica, resultado, tamano, lista, mutex_lista)) {
        printf("Se procesa resultado de acceso a memoria y dio NULL");
        free(resultado);
        return NULL;
    }
    printf("Leídos %u bytes desde dir física %u", tamano, dir_fisica);
    log_debug(logger, "Leídos %u bytes desde dir física %u", tamano, dir_fisica);
    return resultado;
}

// Se necesita uint32_t dir_fisica, void* datos, uint32_t tamano, t_list* lista, pthread_mutex_t* mutex_lista
bool escribir_en_memoria(uint32_t dir_fisica, void* datos, uint32_t tamano, t_list* lista, pthread_mutex_t* mutex_lista) {
    if(!procesar_acceso_memoria(MEM_ESCRIBIR, dir_fisica, datos, tamano, lista, mutex_lista)) {
        return false;
    }

    log_debug(logger, "Escritos %u bytes en dir física %u", tamano, dir_fisica);
    return true;
}

t_list* obtener_memory_sticks_segmento(uint32_t base, uint32_t tamano, t_list* lista_ms, pthread_mutex_t* mutex_lista) {
    t_list* resultado = list_create();
    uint32_t bytes_procesados = 0;

    while(bytes_procesados < tamano) {
        uint32_t dir_actual = base + bytes_procesados;

        pthread_mutex_lock(mutex_lista);
        t_data_memory_stick* ms = obtener_memory_stick(dir_actual, lista_ms);
        pthread_mutex_unlock(mutex_lista);

        if(ms == NULL) {
            list_destroy_and_destroy_elements(resultado, free);
            return NULL;
        }

        uint32_t bytes_en_este_stick = calcular_bytes_a_transferir(ms, dir_actual, tamano - bytes_procesados);

        t_segmento_en_stick* seg = malloc(sizeof(t_segmento_en_stick));
        seg->memory_stick = ms;
        seg->dir_en_stick = dir_actual - ms->dir_inicio;
        seg->dir_original = dir_actual;
        seg->tamano = bytes_en_este_stick;

        list_add(resultado, seg);
        bytes_procesados += bytes_en_este_stick;
    }

    return resultado;
}
