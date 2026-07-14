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

                if(leer_archivo(nro_bloque, &tamano_contenido)){
                    t_paquete* a_enviar = crear_paquete(RESP_LEER_SWAP);
                    a_enviar->buffer = crear_buffer(sizeof(uint32_t)+longitud);

                    enviar_paquete(socket_kernel_memory);

                }else {
                    t_paquete* a_enviar = crear_paquete(ERROR_LEER_SWAP);
                    enviar_paquete(socket_kernel_memory);
                }

                

                break;
            case ESCRIBIR_SWAP:

                uint32_t nro_bloque;
                uint32_t tamano_contenido;
                char* contenido;

                leer_buffer(paquete->buffer, &nro_bloque, sizeof(uint32_t));

                uint32_t longitud;
                leer_buffer(buffer, &longitud, sizeof(uint32_t));
                contenido = malloc(longitud);
                leer_buffer(buffer, cadena, longitud);
                buffer->offset += (sizeof(uint32_t) + longitud);
                            
                if(escribir_archivo(nro_bloque, contenido, longitud)) {
                    t_paquete* a_enviar = crear_paquete(RESP_ESCRIBIR_SWAP_OK);
                } else { 
                    t_paquete* a_enviar = crear_paquete(RESP_ESCRIBIR_SWAP_ERROR);
                }

                enviar_paquete(socket_kernel_memory);      

                break;
            default:
                break;
            }

            liberar_paquete(paquete);
        }
    }
}