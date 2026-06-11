#include "mmu.h"
 
t_resultado_traduccion mmu_traducir(uint32_t dir_logica, uint32_t tamano_acceso, uint32_t tam_max_segmento, t_list*  tabla_segmentos) {
    t_resultado_traduccion resultado;
 
    /*num_segmento = floor(dir_logica / tam_max_segmento) 
      desplazamiento_segmento = dir_logica % tam_max_segmento*/
    uint32_t num_segmento = dir_logica / tam_max_segmento;
    uint32_t desplazamiento = dir_logica % tam_max_segmento;
 
    //Buscar el segmento en la tabla
    t_entrada_segmento* entrada = NULL;
    for(int i = 0; i < list_size(tabla_segmentos); i++) {
        t_entrada_segmento* e = list_get(tabla_segmentos, i);
        if(e->id == num_segmento) {
            entrada = e;
            break;
        }
    }
 
    //Si el segmento no existe
    if(entrada == NULL) {
        resultado.seg_fault  = true;
        resultado.dir_fisica = 0;
        return resultado;
    }
 
    //Verificar que el acceso no se pase del límite del segmento
    if(desplazamiento + tamano_acceso > entrada->limite) {
        resultado.seg_fault  = true;
        resultado.dir_fisica = 0;
        return resultado;
    }
 
    resultado.seg_fault  = false;
    resultado.dir_fisica = entrada->base + desplazamiento;
    
    return resultado;
}