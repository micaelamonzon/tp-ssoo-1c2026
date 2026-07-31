#include "swap.h"
#define BYTE 8

//Configuración SWAP
int tamano_swap;
uint32_t tamano_bloque_swap;
int cantidad_total_bloques_swap;
void* puntero_a_bits;
t_bitarray* espacio_swap;
pthread_mutex_t mutex_socket_swap;

void inicializar_manejo_swap(uint32_t cantidad_bloques_swap){
    pthread_mutex_init(&mutex_socket_swap, NULL);
    puntero_a_bits= calloc(cantidad_bloques_swap/BYTE , 1); 
    espacio_swap = bitarray_create_with_mode(puntero_a_bits, cantidad_bloques_swap/BYTE,  LSB_FIRST);
    tamano_swap = (int) (cantidad_bloques_swap * tamano_bloque_swap);
    cantidad_total_bloques_swap = (int) cantidad_bloques_swap ;

}

//A partir del tamaño solicitado, se le retorna un número de bloque que asegura que los siguientes bloques están libres para ser usados también
int obtener_nro_bloque_libre_swap(uint32_t tamano){
    int cantidad_necesaria = tamano / tamano_bloque_swap ; 
    if( tamano % tamano_bloque_swap ) // Si el resto no es cero se le suma un bloque más
            cantidad_necesaria++;
    
    uint32_t bloque_evaluado = 0;
    while(bloque_evaluado < cantidad_total_bloques_swap){
        int encontrados = 0;
        for(int i = 0; i < cantidad_necesaria ; i++){
            if(!(bitarray_test_bit(espacio_swap, bloque_evaluado+i))) // 1 ocupado, 0 libre
            {
                encontrados++;
            } else{
                break;
            }
        }
        if(cantidad_necesaria != encontrados){
            bloque_evaluado++;
        } else {
            return bloque_evaluado;
        }
    }
    //Llega acá si no encontró nada: TODO, ver que hace
    return -1;

}

// Libera n cantidad de bits del bitarray
void liberar_bit_map(uint32_t nro_bloque, uint32_t cantidad){
    for(int i = 0; i < cantidad; i++){
        bitarray_clean_bit(espacio_swap, nro_bloque + i);
    }
}

// Ocupa n cantidad de bits del bitarray
void ocupar_bit_map(uint32_t nro_bloque, uint32_t cantidad){
    for(int i = 0; i < cantidad; i++){
        bitarray_set_bit(espacio_swap, nro_bloque + i);
    }
}

void liberar_estructuras_swap(){
    bitarray_destroy(espacio_swap);
    free(puntero_a_bits);
}