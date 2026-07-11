#include "atender_kernel_memory.h"

void atender_kernel_memory(){

    while(1){
        
        t_paquete *paquete = recibir_paquete(socket_kernel_memory);
        
        if(paquete == NULL){
            log_error(logger, "Kernel Memory Desconectado. Se finaliza el proceso.");

            fclose(archivo);
            return;

        } else {
            
            switch (paquete->codigo_operacion)
            {
            case LEER_SWAP:
                uint32_t nro_bloque;
                uint32_t tamano_contenido;
                char* contenido;

                leer_buffer(paquete->buffer, &nro_bloque, sizeof(uint32_t));

                leer_archivo(nro_bloque);

                t_paquete* a_enviar = crear_paquete(RESP_LEER_SWAP);

                break;
            case ESCRIBIR_SWAP:

                uint32_t nro_bloque;
                uint32_t tamano_contenido;
                char* contenido;

                leer_buffer(paquete->buffer, &nro_bloque, sizeof(uint32_t));
                leer_buffer_string(paquete->buffer,contenido);   

                
                escribir_archivo(nro_bloque, contenido);


                t_paquete* a_enviar = crear_paquete(RESP_ESCRIBIR_SWAP);

                break;
            default:
                break;
            }

            liberar_paquete(paquete);
        }
    }
}