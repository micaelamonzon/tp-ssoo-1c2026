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

    //Inicializamos el mutex propio de este Memory Stick
    pthread_mutex_init(&(nuevo_ms->mutex_acceso_memory_stick), NULL);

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
static t_data_memory_stick* buscar_memory_stick(uint32_t dir_fisica, t_list* lista, pthread_mutex_t* mutex_lista) {
    pthread_mutex_lock(mutex_lista);
    t_data_memory_stick* memory_stick = obtener_memory_stick(dir_fisica, lista);
    pthread_mutex_unlock(mutex_lista);
    return memory_stick;
}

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
    pthread_mutex_lock(&(memory_stick->mutex_acceso_memory_stick));
    enviar_paquete(paquete, memory_stick->socket);
    t_paquete* respuesta = recibir_paquete(memory_stick->socket);
    pthread_mutex_unlock(&(memory_stick->mutex_acceso_memory_stick));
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

static bool procesar_acceso_memoria(t_op_memoria op, uint32_t dir_fisica, void* buffer_datos, uint32_t tamanio, t_list* lista, pthread_mutex_t* mutex_lista) {
    uint32_t bytes_procesados = 0;

    //Recorre toda la operación en partes, dividiéndola entre los memory sticks necesarios
    while(bytes_procesados < tamanio) {
        uint32_t dir_actual = dir_fisica + bytes_procesados;

        //Busca el memory stick correspondiente a la dirección actual
        t_data_memory_stick* memory_stick = buscar_memory_stick(dir_actual, lista, mutex_lista);
        if(memory_stick == NULL) {
            log_error(logger, "No se encontró memory stick para dirección física %u", dir_actual);
            return false;
        }

        //Calcula cuántos bytes se pueden transferir sin salir del rango de este stick
        uint32_t bytes_a_transferir = calcular_bytes_a_transferir(memory_stick, dir_actual, tamanio - bytes_procesados);

        //Traduce la dirección física a dirección relativa dentro del stick
        uint32_t dir_en_stick = dir_actual - memory_stick->dir_inicio;

        //Arma el paquete con la porción correspondiente del buffer (lectura o escritura)
        t_paquete* paquete = armar_paquete_acceso(op, dir_en_stick, bytes_a_transferir, buffer_datos, bytes_procesados);

        //Envía la request al stick y espera la respuesta
        t_paquete* respuesta = enviar_y_recibir_respuesta(paquete, memory_stick);
        liberar_paquete(paquete);

        //Verifica que la respuesta sea válida según la operación realizada
        if(!respuesta_es_valida(op, respuesta)) {
            log_error(logger, "Respuesta inválida (op=%d, dir_en_stick=%u)", op, dir_en_stick);
            if(respuesta) liberar_paquete(respuesta);
            return false;
        }

        //En caso de lectura, copia los datos recibidos en la posición correcta del buffer final
        aplicar_resultado(op, respuesta, buffer_datos, bytes_procesados, bytes_a_transferir);
        liberar_paquete(respuesta);

        //Avanza la cantidad de bytes ya procesados
        bytes_procesados += bytes_a_transferir;
    }

    //Si todas las partes fueron exitosas, la operación completa se considera OK
    return true;
}

void* leer_de_memoria(uint32_t dir_fisica, uint32_t tamanio, t_list* lista, pthread_mutex_t* mutex_lista) {
    void* resultado = malloc(tamanio);
    if(resultado == NULL) {
        log_error(logger, "Leer de memoria: malloc falló para %u bytes", tamanio);
        return NULL;
    }

    if(!procesar_acceso_memoria(MEM_LEER, dir_fisica, resultado, tamanio, lista, mutex_lista)) {
        free(resultado);
        return NULL;
    }

    log_debug(logger, "Leídos %u bytes desde dir física %u", tamanio, dir_fisica);
    return resultado;
}

bool escribir_en_memoria(uint32_t dir_fisica, void* datos, uint32_t tamanio, t_list* lista, pthread_mutex_t* mutex_lista) {
    if(!procesar_acceso_memoria(MEM_ESCRIBIR, dir_fisica, datos, tamanio, lista, mutex_lista)) {
        return false;
    }

    log_debug(logger, "Escritos %u bytes en dir física %u", tamanio, dir_fisica);
    return true;
}

t_list* obtener_memory_sticks_segmento(uint32_t base, uint32_t tamanio, t_list* lista_ms, pthread_mutex_t* mutex_lista) {
    t_list* resultado = list_create();
    uint32_t bytes_procesados = 0;

    while(bytes_procesados < tamanio) {
        uint32_t dir_actual = base + bytes_procesados;

        pthread_mutex_lock(mutex_lista);
        t_data_memory_stick* ms = obtener_memory_stick(dir_actual, lista_ms);
        pthread_mutex_unlock(mutex_lista);

        if(ms == NULL) {
            list_destroy_and_destroy_elements(resultado, free);
            return NULL;
        }

        uint32_t bytes_en_este_stick = calcular_bytes_a_transferir(ms, dir_actual, tamanio - bytes_procesados);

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