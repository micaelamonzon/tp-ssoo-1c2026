#ifndef UTILS_H_
#define UTILS_H_

#include <stdio.h>
#include <stdlib.h>

int crear_conexion(char* ip, char* puerto);
void liberar_conexion(int socket_cliente);


#endif /* UTILS_H_ */