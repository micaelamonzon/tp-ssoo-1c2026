#ifndef SWAP_H_
#define SWAP_H_

#include <commons/bitarray.h>
#include <stdint.h>
#include <stdlib.h>
#include <pthread.h>


// Bitarray
extern t_bitarray* espacio_swap;

//Configuración SWAP
extern int tamano_swap;
extern uint32_t tamano_bloque_swap;
extern int cantidad_total_bloques_swap;
extern void* puntero_a_bits;
extern pthread_mutex_t mutex_socket_swap;

void inicializar_manejo_swap(uint32_t cantidad_bloques_swap);
void liberar_estructuras_swap();

// Manejo de Bloques y Alocación
int obtener_nro_bloque_libre_swap(uint32_t tamano);
void liberar_bit_map(uint32_t nro_bloque, uint32_t tamano);
void ocupar_bit_map(uint32_t nro_bloque, uint32_t cantidad);


#endif 
