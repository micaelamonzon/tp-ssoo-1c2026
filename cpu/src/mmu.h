#ifndef MMU_H
#define MMU_H
 
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <commons/collections/list.h>
#include <utils/contexto.h> //t_segmento
#include "globals.h"

typedef struct {
    uint32_t dir_fisica;
    bool seg_fault;
} t_resultado_traduccion;

t_resultado_traduccion mmu_traducir(uint32_t dir_logica, uint32_t tamano_acceso, t_list*  tabla_segmentos);

#endif