#include "mensajes.h"

// Crea un buffer vacío de tamaño size y offset 0
t_buffer *crear_buffer(uint32_t size){
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size= size;
    buffer->offset=0;
    buffer->stream= malloc(buffer->size);

    return buffer;
};

// Libera la memoria asociada al buffer
void destruir_buffer(t_buffer *buffer){
    free(buffer->stream);
    free(buffer);
};

// Agrega un stream al buffer en la posición actual y avanza el offset
void anadir_a_buffer(t_buffer *buffer, void *data, uint32_t size){
    memcpy(buffer->stream + buffer->offset, data, size);
    buffer->offset += size;
};

// Guarda size bytes del principio del buffer en la dirección data y avanza el offset
void leer_buffer(t_buffer *buffer, void *data, uint32_t size){
    memcpy(&(data), buffer->stream + buffer->offset, size);
    buffer->offset += size;
};

// Crea un paquete indicando su código de operación SIN crear el buffer
t_paquete* crear_paquete(t_codigo_operacion codigo){
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = codigo;

    return paquete;
};

// Libera la memoria asociada al paquete
void liberar_paquete(t_paquete* paquete){
    destruir_buffer(paquete->buffer);
    free(paquete);
};

//Devuelve el tamaño del paquete
int tamano_paquete(t_paquete* paquete){
    return sizeof(int8_t) + sizeof(int32_t) + paquete->buffer->size; // Tamaño es igual al tamaño del codigo + tamaño del int que indica el tamaño del buffer + el tamaño de lo guardado en el buffer
}