#include "mensajes.h"

// Crea un buffer vacío de tamaño size y offset 0
t_buffer *crear_buffer(uint32_t size){
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size= size;
    buffer->offset=0;
    buffer->stream= malloc(buffer->size);

    return buffer;
};

// Libera la memoria asociada al buffer
void destruir_buffer(t_buffer *buffer){
    if(buffer){
        free(buffer->stream);
        free(buffer);
    }

};

// Agrega un stream al buffer en la posición actual y avanza el offset
void anadir_a_buffer(t_buffer *buffer, void *data, uint32_t size){
    memcpy(buffer->stream + buffer->offset, data, size);
    buffer->offset += size;
};

// TODO REvisar esto
// Lee la longitud del string, reserva memoria y copia esos bytes a un string allocado 
char* leer_buffer_string(t_buffer *buffer){
    uint32_t longitud;
    leer_buffer(buffer, &longitud, sizeof(uint32_t));
    char *cadena = malloc(longitud);
    leer_buffer(buffer, cadena, longitud);
    return cadena;
};

// Añade un char* al buffer y calcula por sí mismo su largo
void aniadir_buffer_string(t_buffer* buffer, char* cadena){
    uint32_t longitud = strlen(cadena) + 1; // Strlen no cuenta el centinela final
    anadir_a_buffer(buffer, &longitud, sizeof(uint32_t));
    anadir_a_buffer(buffer, cadena, longitud);
};

// Guarda size bytes del principio del buffer en la dirección data y avanza el offset
void leer_buffer(t_buffer *buffer, void *data, uint32_t size){
    memcpy(data, buffer->stream + buffer->offset, size);
    buffer->offset += size;
};

// Crea un paquete indicando su código de operación SIN crear el buffer
t_paquete* crear_paquete(t_codigo_operacion codigo){
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = codigo;
    paquete->buffer = NULL;
    return paquete;
};

// Libera la memoria asociada al paquete
void liberar_paquete(t_paquete* paquete){
    destruir_buffer(paquete->buffer);
    free(paquete);
};

//Devuelve el tamaño del paquete
uint32_t tamano_paquete(t_paquete* paquete){
    if(paquete->buffer){
      return (uint32_t) sizeof(uint8_t) + sizeof(uint32_t) + paquete->buffer->size; // Tamaño es igual al tamaño del codigo + tamaño del int que indica el tamaño del buffer + el tamaño de lo guardado en el buffer
    } else {
        return (uint32_t) sizeof(uint8_t) + sizeof(uint32_t);
    }
}

// Envía un PAQUETE al SOCKET indicado
void enviar_paquete(t_paquete* paquete, int socket) {
    // Armamos todo en un bloque contiguo de memoria y lo mandamos de una vez
    int total = tamano_paquete(paquete);
    void* a_enviar = malloc(total);
    int offset = 0;

    memcpy(a_enviar + offset, &paquete->codigo_operacion, sizeof(uint8_t));
    offset += sizeof(uint8_t);

    //Hay paquetes cuyo único contenido es el código de operacion y buffer es NULL, por ello hay que hacer un chequeo o habrá segmentation fault
    if(paquete->buffer){
        //Tamaño del buffer
        memcpy(a_enviar + offset, &paquete->buffer->size, sizeof(uint32_t));
        offset += sizeof(uint32_t);
        //Contenido del buffer
        memcpy(a_enviar + offset, paquete->buffer->stream, paquete->buffer->size);

        printf("Se envía paquete de codigo %d a FD %d de tamaño %ld \n", paquete->codigo_operacion, socket, paquete->buffer->size);     
    } else {
        uint32_t buffer_vacio = 0;
        memcpy(a_enviar + offset, &buffer_vacio, sizeof(uint32_t));
        printf("Se envía paquete a FD %d si buffer adicional \n", socket);    
    }

    

    send(socket, a_enviar, total, 0);

    free(a_enviar);
    
    liberar_paquete(paquete);
}

t_paquete* recibir_paquete(int socket) {
    // Primero leemos el codigo de operacion
    uint8_t codigo;
    if (recv(socket, &codigo, sizeof(uint8_t), MSG_WAITALL) <= 0) {
        return NULL;
    }

    
    // Despues el tamaño del buffer
    uint32_t size;
    if (recv(socket, &size, sizeof(uint32_t), MSG_WAITALL) <= 0) {
        return NULL;
    }
    printf("Recibo mensaje del socket: %d. Código: %d. De tamaño %ld \n", socket, codigo, size);
    t_paquete* paquete = crear_paquete((t_codigo_operacion)codigo);

    if(size){
        t_buffer* buffer = crear_buffer(size);

        if (size > 0 && recv(socket, buffer->stream, size, MSG_WAITALL) <= 0) {
            destruir_buffer(buffer);
            return NULL;
        }      
        
        paquete->buffer = buffer;   
    }

    return paquete;
}

//Extraer buffer <-- CPU
char* extraer_buffer(t_buffer* buffer) {
    uint32_t length;
    leer_buffer(buffer, &length, sizeof(uint32_t));
    char* texto = malloc(length);
    leer_buffer(buffer, texto, length);
    return texto;
}