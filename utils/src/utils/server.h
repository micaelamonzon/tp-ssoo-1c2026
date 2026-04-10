#ifndef UTILS_SERVER_H_
#define UTILS_SERVER_H_

#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <commons/log.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>
#include <commons/config.h>


/**
* @brief Devuelve un fd para un servidor que queda en espera para ser usado.
* @param logger Logger a utilizar para informar 
* @return Socket del servidor
*/

extern t_log* logger;

int iniciar_servidor(int puerto);

int esperar_cliente(int, t_log*);
int recibir_operacion(int);

#endif