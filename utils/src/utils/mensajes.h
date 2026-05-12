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
    IO_HANDSHAKE,
    MEMORY_STICK_HANDSHAKE,
    //kernel memory
    CPU_HANDSHAKE,
    EXEC_PROCESS,
    READ_MEM,
    READ_MEM_OK,
    WRITE_MEM,
    WRITE_MEM_OK,
    OUT_OF_MEMORY,
    OK,
    ERROR
} t_confirmacion;

typedef enum {
<<<<<<< HEAD
    //Ciclo de instrucción
    SOLICITAR_CONTEXTO,
    FETCH_INSTRUCCION,
    ACTUALIZAR_CONTEXTO,
    // HANDSHAKES
    CPU_HANDSHAKE,
    IO_HANDSHAKE,
    MEMORY_STICK_HANDSHAKE,
    SWAP_HANDSHAKE,
    KERNEL_SCHEDULER_HANDSHAKE,
    ENVIO_MEMORY_STICK,
=======
    IO_HANDSHAKE,
    MEMORY_STICK_HANDSHAKE,
    //kernel memory
    CPU_HANDSHAKE,
    EXEC_PROCESS,
    READ_MEM,
    READ_MEM_OK,
    WRITE_MEM,
    WRITE_MEM_OK,
    OUT_OF_MEMORY,
>>>>>>> b9e9042 (utils-contexto-kernelmemory-enviarinst)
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
    BSOD,

    PROCESO_DESALOJADO,

    DESPACHAR_PROCESO,
    INTERRUMPIR_PROCESO,

    IO_EJECUTAR,
    IO_FINALIZADA,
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
void aniadir_paquete_string(t_paquete*paquete, char* s);

void leer_buffer(t_buffer *buffer, void *data, uint32_t size);
void leer_paquete_string(t_paquete*paquete, char* s);

t_paquete* crear_paquete(t_codigo_operacion codigo);
void liberar_paquete(t_paquete* paquete);
int tamano_paquete(t_paquete* paquete);
void enviar_paquete(t_paquete* paquete, int socket);
t_paquete* recibir_paquete(int socket);
char* extraer_buffer(t_buffer* buffer);

#endif