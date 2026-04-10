#include "server.h"



int iniciar_servidor(int puerto)
{
    int err;

	int socket_servidor;
    char puerto_str[10];

    sprintf(puerto_str, "%d", puerto);

	struct addrinfo hints, *servinfo;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	err = getaddrinfo(NULL, puerto_str, &hints, &servinfo);

	// Si dio 0, fue satisfactorio, si no, se aborta 
    /*
    if(err != 0) { 
        log_error(logger, "Error en getaddrinfo: %s", gai_strerror(err));
        abort();
    }
    */
	socket_servidor = socket(servinfo->ai_family,
                        servinfo->ai_socktype,
                        servinfo->ai_protocol);
    /*
	if (socket_servidor == -1) {
        log_error(logger, "No se pudo crear el socker: %s", strerror(errno));
		freeaddrinfo(servinfo);
		abort();
	} */

	// Asociamos el socket a un puerto
	err = setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEPORT, &(int){1}, sizeof(int));
    /*
    // Corroboro que no haya fallado
    if(err==-1) {
        log_error(logger, "Error en setsockopt: %s", strerror(errno));
        abort();
    }*/

	err = bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);
    /*
    // Corroboro que no haya fallado
    if(err==-1){
        log_error(logger, "Error en bind: %s", strerror(errno));
        freeaddinfo(servinfo);
        close(socket_servidor);
        abort();
    }*/
    
	// Escuchamos las conexiones entrantes
	err = listen(socket_servidor, SOMAXCONN);

    // Corroboro que no haya fallado
    /*
    if(err == -1) {
        log_error(logger, "Error en listen: %s", strerror(errno));
        freeaddinfo(servinfo);
        close(socket_servidor);
        abort();
    } */

    // Libero memoria getaddrinfo
	freeaddrinfo(servinfo);

	log_trace(logger, "Listo para escuchar a mi cliente");

	return socket_servidor;
}

int esperar_cliente(int socket_servidor, t_log* logger) {

    int err; // Para el manejo de errores

    // Aceptamos un nuevo cliente
    int socket_cliente = accept(socket_servidor, NULL, NULL); 

    // Chequeo de Errores
    /*
    if(err == -1){
        log_error(logger, "Error en bind: %s", strerror(errno));
        abort();
    }*/
    
    log_info(logger, "Se conectó un cliente");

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