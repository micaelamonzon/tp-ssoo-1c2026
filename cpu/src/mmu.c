#include "mmu.h"
 
static t_segmento* buscar_segmento(t_list* tabla_segmentos, uint32_t num_segmento) {
    for(int i = 0; i < list_size(tabla_segmentos); i++) {
        t_segmento* segmento = list_get(tabla_segmentos, i);
        if(segmento->id == num_segmento) {
            return segmento;
        }
    }
    return NULL;
}

t_resultado_traduccion mmu_traducir(uint32_t dir_logica, uint32_t tamano_acceso, t_list* tabla_segmentos) {
    t_resultado_traduccion resultado = { .seg_fault = true, .dir_fisica = 0 };
    
    uint32_t num_segmento = dir_logica / tam_max_segmento;
    uint32_t desplazamiento = dir_logica % tam_max_segmento;
 
    t_segmento* segmento = buscar_segmento(tabla_segmentos, num_segmento);
 
    if (segmento == NULL || (desplazamiento + tamano_acceso > segmento->tamano)) {
        return resultado;
    }
    
    resultado.seg_fault = false;
    resultado.dir_fisica = segmento->base + desplazamiento;
    
    return resultado;
}