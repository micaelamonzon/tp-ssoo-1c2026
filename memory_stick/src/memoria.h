#ifndef MEMORIA_H
#define MEMORIA_H

#include <utils/mensajes.h>
#include <utils/cliente.h>
#include <commons/log.h>
#include <commons/string.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>   //Para el usleep
#include "globals.h"

void inicializar_memoria();
bool tamanio_valido(uint32_t direccion_fisica, uint32_t tamanio);

//TODO: chequear que protocolo se utiliza o cuando

//Por bytes
t_paquete* leer_memoria(int socket, uint32_t direccion_fisica, uint32_t tamanio);
t_paquete* escribir_memoria(int socket, uint32_t direccion_fisica, void* datos, uint32_t tamanio);

//Por string
t_paquete* leer_memoria_string(int socket, uint32_t direccion_fisica, uint32_t tamanio);
t_paquete* escribir_memoria_string(int socket, uint32_t direccion_fisica, char* datos);

#endif