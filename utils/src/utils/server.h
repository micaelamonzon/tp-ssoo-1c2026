#ifndef UTILS_SERVER_H_
#define UTILS_SERVER_H_

#include <stdlib.h>
#include <stdio.h>
/**
* @brief Devuelve un fd para un servidor que queda en espera para ser usado.
* @param logger utilizado
* @return Socket del servidor
*/
int iniciar_servidor(t_log*);

int esperar_cliente(int);
int recibir_operacion(int);

#endif