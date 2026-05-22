#include "cliente.h"

int crear_conexion(char *ip, char* puerto) { 
    struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;

	getaddrinfo(ip, puerto, &hints, &server_info);

	int socket_cliente = socket(server_info->ai_family,
								server_info->ai_socktype,
                         		server_info->ai_protocol);
    
    if(connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen) == -1){
        printf("Error en conexion: %s",strerror(errno));
		liberar_conexion(socket_cliente);
        freeaddrinfo(server_info);
        return -1;
    }
	
	freeaddrinfo(server_info);
	
    return socket_cliente;
}

void enviar_mensaje(char* mensaje, int socket_cliente){
    send(socket_cliente, mensaje, strlen(mensaje) + 1,0);
}

void liberar_conexion(int socket_cliente)
{
	close(socket_cliente);
}
