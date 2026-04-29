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
	PAQUETE,
    PROCESO_NUEVO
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
void realizarHandshake(int socket, t_modulo modulo_servidor);  //para que k.scheduler y k.memory trabajen mulithilo (pthread)
t_modulo recibirHandshake(int socket);
void* atender_cliente(void* socket_void);
void realizarHandshakeSINHILOS(int socket, t_modulo modulo_servidor); //este funciona, probarlo con memory_stick



#endif 
