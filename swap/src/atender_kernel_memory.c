#include "atender_kernel_memory.h"

void atender_kernel_memory(){

    while(1){
        
        t_paquete *paquete = recibir_paquete(socket_kernel_memory);
        
        if(paquete == NULL){
            log_error(logger, "Kernel Memory Desconectado. Se finaliza el proceso.");

            finalizar_swap();
        } else {
            
            switch (paquete->codigo_operacion)
            {
            case OK:
                break;
            default:
                break;
            }
        }
    }
}