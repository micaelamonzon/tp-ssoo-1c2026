#ifndef CONTEXTO_H_
#define CONTEXTO_H_

#include <stdio.h>
#include <stdlib.h>
#include <utils/mensajes.h>
#include <commons/string.h>
#include <commons/log.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>
#include <commons/config.h>
#include <commons/collections/list.h>

typedef enum{
    MEMORIA,
    SWAP
} t_ubicacion;

typedef enum{
    NEW,
    READY,
    EXEC,
    BLOCK,
    SUSP_READY,
    SUSP_BLOCK,
    EXIT_ESTADO
} t_estado;

typedef struct{
    uint32_t pc; //pointer en el archivo de instrucciones
    uint8_t ax,bx,cx,dx;
    uint32_t eax,ebx,ecx,edx,si,di;
} t_registros_cpu;

typedef struct {
    const char* nombre;
    void* direccion;
    size_t tamanio;
} t_registro;

typedef struct {
    uint32_t id;
    t_ubicacion ubicacion; // En dónde está, memoria o SWAP
    uint32_t base;         // direccion fisica donde empieza
    uint32_t tamano;       // tamaño maximo en bytes
} t_segmento;

void anadir_paquete_registros(t_paquete *paquete, t_registros_cpu *registros);
void leer_paquete_registros(t_paquete *paquete, t_registros_cpu *registros);
uint32_t tamano_buffer_registros();

t_list* leer_paquete_tabla_segmentos(t_paquete *paquete);
void anadir_paquete_tabla_segmentos(t_paquete *paquete, t_list *tabla_segmentos);
uint32_t tamanio_segmento();

void liberar_tabla_segmentos(t_list** tabla_segmentos);
t_paquete* crear_paquete_con_pid(t_codigo_operacion codigo_operacion, uint32_t pid);
uint32_t leer_pid_de_paquete(t_paquete* paquete);

#endif