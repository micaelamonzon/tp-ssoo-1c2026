#include "memoria.h"

static pthread_mutex_t mutex_memory_stick;

void inicializar_memoria(){
    espacio_reservado = malloc(tamanio_memoria);
    memset(espacio_reservado, 0, tamanio_memoria);
    pthread_mutex_init(&mutex_memory_stick, NULL);  //Se inicializa el mutex
}

bool tamanio_valido(uint32_t direccion_fisica, uint32_t tamanio){
    return (direccion_fisica + tamanio) <= (uint32_t)tamanio_memoria;
}

//Esto es por si el protocolo se maneja a través de bytes...
t_paquete* leer_memoria(int socket, uint32_t direccion_fisica, uint32_t tamanio){
    t_paquete* nuevo_paquete = crear_paquete(LEER_MEM_OK);
    nuevo_paquete->buffer = crear_buffer(tamanio);
    void* datos = malloc(tamanio); //No uso string_new() porque eso reserva solo 1 byte y yo necesito tamanio bytes

    usleep(memory_delay * 1000);

    pthread_mutex_lock(&mutex_memory_stick);
    memcpy(datos, espacio_reservado + direccion_fisica, tamanio);
    pthread_mutex_unlock(&mutex_memory_stick);

    anadir_a_buffer(nuevo_paquete->buffer, datos, tamanio);
    free(datos);
    return nuevo_paquete;
}

t_paquete* escribir_memoria(int socket, uint32_t direccion_fisica, void* datos, uint32_t tamanio){
    t_paquete* nuevo_paquete = crear_paquete(ESCRIBIR_MEM_OK);
    nuevo_paquete->buffer = crear_buffer(0);

    usleep(memory_delay * 1000);

    pthread_mutex_lock(&mutex_memory_stick);
    memcpy(espacio_reservado + direccion_fisica, datos, tamanio);
    pthread_mutex_unlock(&mutex_memory_stick);

    return nuevo_paquete;
}

//Esto es por si el protocolo se maneja a través de strings...
t_paquete* leer_memoria_string(int socket, uint32_t direccion_fisica, uint32_t tamanio){
    t_paquete* nuevo_paquete = crear_paquete(LEER_MEM_OK);
    uint32_t buffer_size = sizeof(uint32_t) + tamanio;
    nuevo_paquete->buffer = crear_buffer(buffer_size);
    char* datos = malloc(tamanio);

    usleep(memory_delay * 1000);

    pthread_mutex_lock(&mutex_memory_stick);
    memcpy(datos, espacio_reservado + direccion_fisica, tamanio);
    pthread_mutex_unlock(&mutex_memory_stick);

    aniadir_paquete_string(nuevo_paquete, datos);
    free(datos);
    return nuevo_paquete;
}

t_paquete* escribir_memoria_string(int socket, uint32_t direccion_fisica, char* datos){
    uint32_t tamanio = string_length(datos);
    t_paquete* nuevo_paquete = crear_paquete(ESCRIBIR_MEM_OK);
    nuevo_paquete->buffer = crear_buffer(0);

    usleep(memory_delay * 1000);

    pthread_mutex_lock(&mutex_memory_stick);
    memcpy(espacio_reservado + direccion_fisica, datos, tamanio);
    pthread_mutex_unlock(&mutex_memory_stick);

    return nuevo_paquete;
}