#include "acceso_memoria.h"

static bool procesar_acceso_memoria(t_op_memoria op, uint32_t dir_fisica, void* buffer_datos, uint32_t tamanio) {
    uint32_t bytes_procesados = 0;

    while(bytes_procesados < tamanio) {
        uint32_t dir_actual = dir_fisica + bytes_procesados;

        pthread_mutex_lock(&mutex_lista_memory_sticks);
        t_data_memory_stick* memory_stick = obtener_memory_stick(dir_actual, lista_data_memory_sticks);
        pthread_mutex_unlock(&mutex_lista_memory_sticks);

        if(memory_stick == NULL) {
            log_error(logger, "acceso_memoria: no se encontró memory stick para dir física %u", dir_actual);
            return false;
        }

        uint32_t fin_stick = memory_stick->dir_inicio + memory_stick->tamano;
        uint32_t bytes_disponibles = fin_stick - dir_actual;
        uint32_t bytes_a_transferir = (tamanio - bytes_procesados < bytes_disponibles) ? tamanio - bytes_procesados : bytes_disponibles;

        uint32_t dir_en_stick = dir_actual - memory_stick->dir_inicio;

        //Armado del Paquete según la operación
        t_paquete* paquete = NULL;
        switch(op) {
            case MEM_LEER:
                paquete = crear_paquete(LEER_MEM);
                paquete->buffer = crear_buffer(sizeof(uint32_t) * 2);
                anadir_a_buffer(paquete->buffer, &dir_en_stick, sizeof(uint32_t));
                anadir_a_buffer(paquete->buffer, &bytes_a_transferir, sizeof(uint32_t));
                break;

            case MEM_ESCRIBIR:
                paquete = crear_paquete(ESCRIBIR_MEM);
                paquete->buffer = crear_buffer(sizeof(uint32_t) * 2 + bytes_a_transferir);
                anadir_a_buffer(paquete->buffer, &dir_en_stick, sizeof(uint32_t));
                anadir_a_buffer(paquete->buffer, &bytes_a_transferir, sizeof(uint32_t));
                anadir_a_buffer(paquete->buffer, (uint8_t*)buffer_datos + bytes_procesados, bytes_a_transferir);
                break;
        }

        pthread_mutex_lock(&mutex_acceso_memory_sticks);
        enviar_paquete(paquete, memory_stick->socket);
        t_paquete* respuesta = recibir_paquete(memory_stick->socket);
        pthread_mutex_unlock(&mutex_acceso_memory_sticks);
        
        liberar_paquete(paquete);

        //Recepción y validación de la respuesta
        t_paquete* respuesta = recibir_paquete(memory_stick->socket);
        
        uint32_t cod_esperado = (op == MEM_LEER) ? LEER_MEM_OK : ESCRIBIR_MEM_OK;
        if(respuesta == NULL || respuesta->codigo_operacion != cod_esperado) {
            log_error(logger, "acceso_memoria: respuesta inválida (op=%d, dir_en_stick=%u)", op, dir_en_stick);
            if (respuesta) liberar_paquete(respuesta);
            return false;
        }

        //Procesamiento del resultado
        switch(op) {
            case MEM_LEER:
                // Copiamos lo que nos mandó el stick al buffer de destino
                leer_buffer(respuesta->buffer, (uint8_t*)buffer_datos + bytes_procesados, bytes_a_transferir);
                break;

            case MEM_ESCRIBIR:
                //No hay nada que leer del buffer en la escritura, solo confirmar OK
                break;
        }

        liberar_paquete(respuesta);
        bytes_procesados += bytes_a_transferir;
    }

    return true;
}

void* leer_de_memoria(uint32_t dir_fisica, uint32_t tamanio) {
    void* resultado = malloc(tamanio);
    if(resultado == NULL) {
        log_error(logger, "leer_de_memoria: malloc falló para %u bytes", tamanio);
        return NULL;
    }

    if(!procesar_acceso_memoria(MEM_LEER, dir_fisica, resultado, tamanio)) {
        free(resultado);
        return NULL;
    }

    log_debug(logger, "leer_de_memoria: leídos %u bytes desde dir física %u", tamanio, dir_fisica);
    return resultado;
}

bool escribir_en_memoria(uint32_t dir_fisica, void* datos, uint32_t tamanio) {
    if(!procesar_acceso_memoria(MEM_ESCRIBIR, dir_fisica, datos, tamanio)) {
        return false;
    }

    log_debug(logger, "escribir_en_memoria: escritos %u bytes en dir física %u", tamanio, dir_fisica);
    return true;
}