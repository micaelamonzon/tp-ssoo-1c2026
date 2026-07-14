#include "swap.h"
#define BYTE = 8

t_bitarray* espacio_swap;
int tamano_swap;

inicializar_manejo_swap(uint32_t cantidad_bloques_swap){
    void* puntero_a_bits = calloc(cantidad_bloques_swap/BYTE); 
    bitarray_create_with_mode(puntero_a_bits, cantidad_bloques_swap/BYTE,  LSB_FIRST);
    tamano_swap = (int) (cantidad_bloques_swap * tamano_bloque_swap);

}