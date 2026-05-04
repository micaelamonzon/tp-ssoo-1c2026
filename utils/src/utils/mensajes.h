#ifndef MENSAJES_H
#define MENSAJES_H

#include <stdint.h>
#include <string.h>
#include <stdlib.h>

typedef enum {
    CPU_HANDSHAKE

} t_codigo_operacion;

typedef struct {
    uint32_t size; // Tamaño del payload
    uint32_t offset; // Desplazamiento dentro del payload
    void* stream; // Payload
} t_buffer;

typedef struct {
    uint8_t codigo_operacion;
    t_buffer* buffer;
} t_paquete;

t_buffer *crear_buffer(uint32_t size);
void destruir_buffer(t_buffer *buffer);
void anadir_a_buffer(t_buffer *buffer, void *data, uint32_t size);
void leer_buffer(t_buffer *buffer, void *data, uint32_t size);
t_paquete* crear_paquete(t_codigo_operacion codigo);
void liberar_paquete(t_paquete* paquete);
int tamano_paquete(t_paquete* paquete);


#endif