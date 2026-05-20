#include "server.h"

int iniciar_servidor(char* host, char* port)
{
    int fd;

    struct addrinfo hints, *server_info;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;
    hints.ai_protocol = 0;
    hints.ai_canonname = NULL;

    if (getaddrinfo(host, port, &hints, &server_info) != 0) {
        return -1; 
    }

    struct addrinfo *addr;

    for (addr = server_info; addr != NULL; addr = addr->ai_next)
    {
        fd = socket(addr->ai_family, addr->ai_socktype,
                    addr->ai_protocol);
        if (fd == -1)
            continue;

        const int enable = 1;
        if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)) < 0)
            close(fd);

        if (bind(fd, addr->ai_addr, addr->ai_addrlen) == 0)
            break; /* Success */

        // this means that the we could not bind the socket, so close it and try next one.
        close(fd);
    }

    freeaddrinfo(server_info);

    if (addr == NULL)
        return -1;

    int listening = listen(fd, SOMAXCONN);

    if (listening == -1)
        return -1;

    return fd;
	/*int socket_servidor;

	struct addrinfo hints, *servinfo;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(ip, puerto, &hints, &servinfo);

	socket_servidor = socket(servinfo->ai_family,
                        servinfo->ai_socktype,
                        servinfo->ai_protocol);
   
	setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int));
   
	bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);

	// Escuchamos las conexiones entrantes
	listen(socket_servidor, SOMAXCONN);

    // Libero memoria getaddrinfo
	freeaddrinfo(servinfo);


	return socket_servidor;*/
}

int esperar_cliente(int socket_servidor) {
    // Aceptamos un nuevo cliente
    int socket_cliente = accept(socket_servidor, NULL, NULL); 

    return socket_cliente;
}

int recibir_operacion(int socket_cliente) {
    int cod_op;

    if(recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
        return cod_op;
    else {
        close(socket_cliente);
        return -1;
    }
}