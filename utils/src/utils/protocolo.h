#ifndef UTILS_PROTOCOLO_H_
#define UTILS_PROTOCOLO_H_

#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>
#include <commons/config.h>
#include <stdint.h>
//Para handshake
typedef enum {
    CPU,
    IO,
    MEMORY_STICK,
    KERNEL_SCHEDULER,
    KERNEL_MEMORY,
    SWAP
} t_modulo;
//Para manejo de mensajes/paquetes
typedef enum {
	MENSAJE,
	PAQUETE
}op_code;

typedef struct{
	int size;
	void* stream;
} t_buffer;

typedef struct{
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;


char* moduloToString(t_modulo modulo); //al correr los modulos, no nos devolvia "nombreDelModuloCorrespondiente" sino numeros enteros (Ej: CPU -> 14653543), por eso esta funcion.
void realizarHandshake(int socket, t_modulo modulo_servidor);
void recibirHandshake(int socket, t_modulo modulo_cliente);

void* serializar_paquete(t_paquete* paquete, int bytes);
int crear_conexion(char *ip, char* puerto);
void enviar_mensaje(char* mensaje, int socket_cliente);
void crear_buffer(t_paquete* paquete);
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
void enviar_paquete(t_paquete* paquete, int socket_cliente);
void eliminar_paquete(t_paquete* paquete);
void liberar_conexion(int socket_cliente);
void* recibir_buffer(int* size, int socket);

#endif 