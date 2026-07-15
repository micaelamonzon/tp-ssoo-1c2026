#ifndef MEMORIA_H
#define MEMORIA_H

#include <utils/mensajes.h>
#include <pthread.h>
#include <unistd.h>
#include "globals.h"

void inicializar_memoria();
void liberar_memoria();
bool tamanio_valido(uint32_t, uint32_t);

t_paquete* leer_memoria(uint32_t, uint32_t);
t_paquete* escribir_memoria(uint32_t, void* datos, uint32_t);

#endif