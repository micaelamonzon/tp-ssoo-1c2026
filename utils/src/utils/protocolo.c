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

void realizarHandshake(int socket, t_modulo modulo) {
    int32_t resultado;

    send(socket, &modulo, sizeof(t_modulo), 0);
    recv(socket, &resultado, sizeof(int32_t), MSG_WAITALL);

    if(resultado == 0) {
        log_info(logger, "## Conectado a %s", moduloToString(modulo));
    } else {
        log_error(logger, "No se pudo conectar");

		close(socket);
        exit(EXIT_FAILURE);
    }
}

t_modulo recibirHandshake(int socket)
{
    t_modulo modulo_cliente;
    int32_t resultOK = 0;
    int32_t resultError = -1;

    recv(socket, &modulo_cliente, sizeof(t_modulo), MSG_WAITALL);

    switch(modulo_cliente)
    {
        case CPU:
        case IO:
        case MEMORY_STICK:
        case KERNEL_SCHEDULER:
        case KERNEL_MEMORY:
        case SWAP:

            send(socket, &resultOK, sizeof(int32_t), 0);

            log_info(logger,"%s de <TAMAÑO> bytes Conectada",moduloToString(modulo_cliente));

            return modulo_cliente;

        default:

            send(socket, &resultError, sizeof(int32_t), 0);
            log_error(logger,"No se pudo conectar al %s",moduloToString(modulo_cliente));

            return modulo_cliente; // o sea -1
    }
}

bool enviar_paquete(t_paquete* paquete, int socket_cliente)
{
	int bytes = paquete->buffer->size + 2*sizeof(int);
	void* a_enviar = serializar_paquete(paquete, bytes);

	int i = send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
	
	return i!=-1;
}

/* Esto de aca era un primer intento
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio){
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio);
    memcpy(paquete->buffer->stream + paquete->buffer->size, valor, tamanio);
    paquete->buffer->size += tamanio;
}
void* serializar_paquete(t_paquete* paquete, int bytes){
    void* magic = malloc(bytes);
    int desplazamiento = 0;
    memcpy(magic + desplazamiento,&(paquete->codigo_operacion),sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(magic + desplazamiento,&(paquete->buffer->size),sizeof(int));
    desplazamiento += sizeof(int);
    memcpy(magic + desplazamiento,paquete->buffer->stream,paquete->buffer->size);

    return magic;
    }

*/

// SERIALIZACION (MUY COMPLEJO, SE SKIPEA -MENTALBREAKDOWN POR EL ATENDER_CLIENTE-)
t_paquete* crear_paquete(void){
	t_paquete* paquete = malloc(sizeof(t_paquete));
	paquete->codigo_operacion = PAQUETE;
	crear_buffer(paquete);
	return paquete;
}

void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio){
	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(int));

	memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(int));
	memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(int), valor, tamanio);

	paquete->buffer->size += tamanio + sizeof(int);
}

void enviar_paquete(t_paquete* paquete,int socket){
    int bytes =paquete->buffer->size + 2 * sizeof(int);

    void* a_enviar =serializar_paquete(paquete,bytes);

    send(socket,a_enviar,bytes,0);

    free(a_enviar);
}

int recibir_operacion(int socket){
    int cod_op;

    if(recv(socket,&cod_op,sizeof(int),MSG_WAITALL) > 0)
        return cod_op;

    else
    {
        close(socket);
        return -1;
    }
}

void* recibir_buffer(int* size,int socket){
    void* buffer;
    recv(socket,size,sizeof(int),MSG_WAITALL);

    buffer = malloc(*size);

    recv(socket,buffer,*size,MSG_WAITALL);
    return buffer;
}

void enviar_mensaje(char* mensaje, int socket_cliente){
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


void crear_buffer(t_paquete* paquete){
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = 0;
	paquete->buffer->stream = NULL;
}

void enviar_paquete(t_paquete* paquete, int socket_cliente){
	int bytes = paquete->buffer->size + 2*sizeof(int);
	void* a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
}
//-----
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


void* atender_cliente(void* socket_void) {
    int socket_cliente = *(int*) socket_void;
    free(socket_void);
    t_modulo modulo = recibirHandshake(socket_cliente);

    log_info(logger, "Se contecto a modulo: %s", moduloToString(modulo));
    close(socket_cliente);
    return NULL;
}



void realizarHandshakeSINHILOS(int socket, t_modulo modulo_servidor) {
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


/*

 // VER
void* recibir_buffer(int* size, int socket)
{
    void * buffer;

    recv(socket, size, sizeof(int), MSG_WAITALL);

    buffer = malloc(*size);
    recv(socket, buffer, *size, MSG_WAITALL);

    return buffer;
}
*/

