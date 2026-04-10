#ifndef UTILS_CLIENTE_H_
#define UTILS_CLIENTE_H_

#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>
#include <commons/config.h>


int crear_conexion(char* ip, char* puerto);//t_log* logger);
void liberar_conexion(int socket_cliente);


#endif 