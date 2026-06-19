#include "acceso_memoria.h"

static bool procesar_acceso_memoria(t_op_memoria op, uint32_t dir_fisica, void* buffer_datos, uint32_t tamanio) {
    uint32_t bytes_procesados = 0;

    while(bytes_procesados < tamanio) {
        uint32_t dir_actual = dir_fisica + bytes_procesados;

        t_data_memory_stick* memory_stick = buscar_memory_stick(dir_actual);
        if(memory_stick == NULL) {
            log_error(logger, "No se encontró memory stick para dirección física %u", dir_actual);
            return false;
        }

        uint32_t bytes_a_transferir = calcular_bytes_a_transferir(memory_stick, dir_actual, tamanio - bytes_procesados);
        uint32_t dir_en_stick = dir_actual - memory_stick->dir_inicio;

        t_paquete* paquete = armar_paquete_acceso(op, dir_en_stick, bytes_a_transferir, buffer_datos, bytes_procesados);
        t_paquete* respuesta = enviar_y_recibir_respuesta(paquete, memory_stick->socket);
        liberar_paquete(paquete);

        if(!respuesta_es_valida(op, respuesta)) {
            log_error(logger, "Respuesta inválida (op=%d, dir_en_stick=%u)", op, dir_en_stick);
            if(respuesta) liberar_paquete(respuesta);
            return false;
        }

        aplicar_resultado(op, respuesta, buffer_datos, bytes_procesados, bytes_a_transferir);
        liberar_paquete(respuesta);

        bytes_procesados += bytes_a_transferir;
    }

    return true;
}

static t_data_memory_stick* buscar_memory_stick(uint32_t dir_fisica) {
    pthread_mutex_lock(&mutex_lista_memory_sticks);
    t_data_memory_stick* memory_stick = obtener_memory_stick(dir_fisica, lista_data_memory_sticks);
    pthread_mutex_unlock(&mutex_lista_memory_sticks);
    return memory_stick;
}

//Calcula cuántos bytes se pueden transferir en este stick antes de necesitar pasar al siguiente
static uint32_t calcular_bytes_a_transferir(t_data_memory_stick* memory_stick, uint32_t dir_actual, uint32_t bytes_restantes) {
    uint32_t fin_stick = memory_stick->dir_inicio + memory_stick->tamano;
    uint32_t bytes_disponibles_en_stick = fin_stick - dir_actual;
    return (bytes_restantes < bytes_disponibles_en_stick) ? bytes_restantes : bytes_disponibles_en_stick;
}

//Arma el paquete a enviar al memory stick, según si la operación es de lectura o escritura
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

static t_paquete* enviar_y_recibir_respuesta(t_paquete* paquete, int socket) {
    pthread_mutex_lock(&mutex_acceso_memory_sticks);
    enviar_paquete(paquete, socket);
    t_paquete* respuesta = recibir_paquete(socket);
    pthread_mutex_unlock(&mutex_acceso_memory_sticks);
    return respuesta;
}

static bool respuesta_es_valida(t_op_memoria op, t_paquete* respuesta) {
    if(respuesta == NULL) return false;
    uint32_t cod_esperado = (op == MEM_LEER) ? LEER_MEM_OK : ESCRIBIR_MEM_OK;
    return respuesta->codigo_operacion == cod_esperado;
}

// Si la operación fue de lectura, copia los bytes recibidos al buffer de destino. Si es de escritura no hay nada para leer del buffer, solo se confirmó el OK
static void aplicar_resultado(t_op_memoria op, t_paquete* respuesta, void* buffer_datos, uint32_t offset, uint32_t bytes_a_transferir) {
    if(op == MEM_LEER) {
        leer_buffer(respuesta->buffer, (uint8_t*)buffer_datos + offset, bytes_a_transferir);
    }
}

void* leer_de_memoria(uint32_t dir_fisica, uint32_t tamanio) {
    void* resultado = malloc(tamanio);
    if(resultado == NULL) {
        log_error(logger, "Leer de memoria: malloc falló para %u bytes", tamanio);
        return NULL;
    }

    if(!procesar_acceso_memoria(MEM_LEER, dir_fisica, resultado, tamanio)) {
        free(resultado);
        return NULL;
    }

    log_debug(logger, "Leídos %u bytes desde dir física %u", tamanio, dir_fisica);
    return resultado;
}

bool escribir_en_memoria(uint32_t dir_fisica, void* datos, uint32_t tamanio) {
    if(!procesar_acceso_memoria(MEM_ESCRIBIR, dir_fisica, datos, tamanio)) {
        return false;
    }

    log_debug(logger, "Escritos %u bytes en dir física %u", tamanio, dir_fisica);
    return true;
}