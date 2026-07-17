#ifndef MENSAJES_H
#define MENSAJES_H

#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <commons/log.h>
#include <commons/string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>
#include <commons/config.h>

typedef enum {
    OK,
    ERROR
} t_confirmacion;

typedef enum {
    // MEMORY STICKS
    RECIBIR_MEM,
    ACCESO_MEM_ERROR,
    //Ciclo de instrucción
    SOLICITAR_CONTEXTO,
    FETCH_INSTRUCCION,
    ACTUALIZAR_CONTEXTO,
    ACTUALIZAR_CONTEXTO_OK,
    // HANDSHAKES
    SWAP_HANDSHAKE,
    KERNEL_SCHEDULER_HANDSHAKE,
    IO_HANDSHAKE,
    MEMORY_STICK_HANDSHAKE,
    CPU_HANDSHAKE,
    KERNEL_SCHEDULER_HANDSHAKE_NOTIF,
    //KernelMemory
    ENVIO_MEMORY_STICK,
    ENVIO_TAM_MAX,
    CREAR_PROCESO,
    ENVIAR_CONTEXTO,
    SIN_INSTRUCCION,
    SIG_INSTRUCCION,
    CREAR_SEGMENTO,
    ELIMINAR_SEGMENTO,
    SUSP_PROCESO,
    DESUSP_PROCESO,
    FINALIZAR_PROCESO,
    EXEC_PROCESS,
    LEER_MEM,
    LEER_MEM_OK,
    ESCRIBIR_MEM,
    ESCRIBIR_MEM_OK,
    OUT_OF_MEMORY,
    MEMORIA_INSUFICIENTE,
    DESALOJAR_PROCESOS,
    MEM_CORRUPT,
    COMPACTAR,
    // SWAP
    LEER_SWAP,
    ESCRIBIR_SWAP,
    RESP_LEER_SWAP,
    ERROR_LEER_SWAP,
    RESP_ESCRIBIR_SWAP_OK,
    RESP_ESCRIBIR_SWAP_ERROR,

    // syscalls
    SLEEP,
    STDIN,
    STDOUT,
    MEM_ALLOC,
    MEM_FREE,
    MUTEX_CREATE,
    MUTEX_LOCK,
    MUTEX_UNLOCK,
    INIT_PROC,
    EXIT,
    MEMORIA_DISPONIBLE,
    SEG_FAULT,
    INICIAR_COMPACTACION,
    FIN_COMPACTACION,
    PROCESO_DESALOJADO,
    DESPACHAR_PROCESO,
    INTERRUMPIR_PROCESO,
    CPU_DESCONECTADA,

    IO_EJECUTAR,
    IO_FINALIZADA
    
} t_codigo_operacion;

typedef enum {
    IO_SLEEP,
    IO_STDIN,
    IO_STDOUT
} t_tipo_io;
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
void aniadir_buffer_string(t_buffer *buffer, char* cadena);

void leer_buffer(t_buffer *buffer, void *data, uint32_t size);
char* leer_buffer_string(t_buffer *buffer);

t_paquete* crear_paquete(t_codigo_operacion codigo);
void liberar_paquete(t_paquete* paquete);
uint32_t tamano_paquete(t_paquete* paquete);
void enviar_paquete(t_paquete* paquete, int socket);
t_paquete* recibir_paquete(int socket);
char* extraer_buffer(t_buffer* buffer);

#endif