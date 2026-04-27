#include "protocolo.h"
extern t_log* logger;

char* moduloToString(t_modulo modulo) {
    switch(modulo) {
        case CPU:
            return "CPU";
        case MEMORY_STICK:
            return "MEMORY_STICK";
        case KERNEL_SCHEDULER:
            return "KERNEL_SCHEDULER";
        case KERNEL_MEMORY:
            return "KERNEL_MEMORY";
        case IO:
            return "IO";
        case SWAP:
            return "SWAP";
        default:
            return "DESCONOCIDO";
    }
}

void realizarHandshake(int socket, t_modulo modulo_servidor) {
    int32_t handshake_cliente = 1;
    int32_t resultado;

    send(socket, &handshake_cliente, sizeof(int32_t), 0);
    recv(socket, &resultado, sizeof(int32_t), MSG_WAITALL);

    if(resultado == 0) {
        log_info(logger, "## Conectado a %s", moduloToString(modulo_servidor));
    }
    else {
        log_error(logger, "No se pudo conectar al %s", moduloToString(modulo_servidor));
        exit(EXIT_FAILURE);
    }
}



void recibirHandshake(int socket, t_modulo modulo_cliente) {
    int32_t handshake_recibido;
    int32_t resultOK = 0;
    int32_t resultError = -1;

    recv(socket, &handshake_recibido, sizeof(int32_t), MSG_WAITALL);
    // CPU
    if (handshake_recibido == 1) {
        send(socket, &resultOK, sizeof(int32_t), 0);
        log_info(logger, "%s de <TAMAÑO> bytes Conectada", moduloToString(modulo_cliente));
    } 
    else {
        send(socket, &resultError, sizeof(int32_t), 0);
        log_error(logger, "No se pudo conectar al %s",moduloToString(modulo_cliente));
        //necesito hacer exit_failure???
    }
}

// SERIALIZACION
void* serializar_paquete(t_paquete* paquete, int bytes)
{
	void * magic = malloc(bytes);
	int desplazamiento = 0;

	memcpy(magic + desplazamiento, &(paquete->codigo_operacion), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(magic + desplazamiento, &(paquete->buffer->size), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(magic + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
	desplazamiento+= paquete->buffer->size;

	return magic;
}

int crear_conexion(char *ip, char* puerto){
	struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(ip, puerto, &hints, &server_info);

	// Ahora vamos a crear el socket.
	// int socket_cliente = 0;
	int socket_cliente = socket(server_info->ai_family,
                         server_info->ai_socktype,
                         server_info->ai_protocol);

	// Ahora que tenemos el socket, vamos a conectarlo
	connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen);

	freeaddrinfo(server_info);

	return socket_cliente;
}

void enviar_mensaje(char* mensaje, int socket_cliente)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = MENSAJE;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = strlen(mensaje) + 1;
	paquete->buffer->stream = malloc(paquete->buffer->size);
	memcpy(paquete->buffer->stream, mensaje, paquete->buffer->size);

	int bytes = paquete->buffer->size + 2*sizeof(int);

	void* a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
	eliminar_paquete(paquete);
}


void crear_buffer(t_paquete* paquete)
{
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = 0;
	paquete->buffer->stream = NULL;
}

t_paquete* crear_paquete(void)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));
	paquete->codigo_operacion = PAQUETE;
	crear_buffer(paquete);
	return paquete;
}

void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio)
{
	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(int));

	memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(int));
	memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(int), valor, tamanio);

	paquete->buffer->size += tamanio + sizeof(int);
}

void enviar_paquete(t_paquete* paquete, int socket_cliente)
{
	int bytes = paquete->buffer->size + 2*sizeof(int);
	void* a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
}

void eliminar_paquete(t_paquete* paquete)
{
	free(paquete->buffer->stream);
	free(paquete->buffer);
	free(paquete);
}

void liberar_conexion(int socket_cliente)
{
	close(socket_cliente);
}
 // VER
void* recibir_buffer(int* size, int socket)
{
    void * buffer;

    recv(socket, size, sizeof(int), MSG_WAITALL);

    buffer = malloc(*size);
    recv(socket, buffer, *size, MSG_WAITALL);

    return buffer;
}
