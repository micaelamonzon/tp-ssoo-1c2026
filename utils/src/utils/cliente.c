#include "cliente.h"

int crear_conexion(char *ip, char* puerto,t_log* logger){
    int err; // Para el manejo de errores

    struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

	err = getaddrinfo(ip, puerto, &hints, &server_info);

    // Chequeo de errores
    if(err != 0) {
        log_error(logger, "Error en getaddrinfo: %s", gai_strerror(err));
        abort();
    }

	int socket_cliente = socket(server_info->ai_family,
								server_info->ai_socktype,
                         		server_info->ai_protocol);

	// Chequeo de errores
    if(socket_cliente == -1){
        freeaddrinfo(server_info);
        abort();
    }
    
    if(connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen) == -1){
        liberar_conexion(socket_cliente);
        freeaddrinfo(server_info);
        abort();
    }
	
	freeaddrinfo(server_info);

    log_trace(logger, "Listo para conectar con el servidor.");
	
    return socket_cliente;
}

void enviar_mensaje(char* mensaje, int socket_cliente){
    send(socket_cliente, mensaje, strlen(mensaje) + 1,0);
}

void liberar_conexion(int socket_cliente)
{
	close(socket_cliente);
}
