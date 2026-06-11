#ifndef MMU_H
#define MMU_H
 
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <commons/collections/list.h>

typedef struct {
    uint32_t id;
    uint32_t base;
    uint32_t limite;
} t_entrada_segmento;

typedef struct {
    uint32_t dir_fisica;
    bool seg_fault;
} t_resultado_traduccion;

t_resultado_traduccion mmu_traducir(uint32_t dir_logica, uint32_t tamano_acceso, uint32_t tam_max_segmento, t_list*  tabla_segmentos);

#endif