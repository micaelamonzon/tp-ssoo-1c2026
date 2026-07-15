#ifndef SWAP_H_
#define SWAP_H_

#include <commons/bitarray.h>
#include <stdint.h>


// Bitarray
extern t_bitarray* espacio_swap;
extern uint32_t siguiente_bloque_libre;

//Configuración SWAP
extern int tamano_swap;
extern uint32_t tamano_bloque_swap;
extern int cantidad_total_bloques_swap;

void inicializar_manejo_swap(uint32_t cantidad_bloques_swap, uint32_t tamano_bloque_swap);


#endif 