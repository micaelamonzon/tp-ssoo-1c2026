#include "atender_kernel_memory.h"

void* atender_kernel_memory(void* args){

    while(1){
        

        t_paquete *paquete = recibir_paquete(socket_kernel_memory);

        if(paquete == NULL){
            log_error(logger, "Kernel Memory Desconectado. Se finaliza el proceso.");

            finalizar_swap();

            return NULL;
            break;
            

        } else {

            uint32_t nro_bloque;
            void* contenido;
            t_paquete* a_enviar;

            switch (paquete->codigo_operacion)
            {
            case LEER_SWAP:

                leer_buffer(paquete->buffer, &nro_bloque, sizeof(uint32_t));
                
                contenido = leer_archivo(nro_bloque);
                
                if(contenido){
                    a_enviar = crear_paquete(RESP_LEER_SWAP);
                    a_enviar->buffer = crear_buffer(sizeof(uint32_t)*2  //Nro de Bloque + Tamaño Contenido + Contenido
                                                    + file_block_size); 
                    anadir_a_buffer(a_enviar->buffer, &nro_bloque , sizeof(uint32_t));
                    anadir_a_buffer(a_enviar->buffer, &file_block_size , sizeof(uint32_t));
                    anadir_a_buffer(a_enviar->buffer, contenido, file_block_size);

                }else {

                    a_enviar = crear_paquete(ERROR_LEER_SWAP);
                    
                }

                enviar_paquete(a_enviar, socket_kernel_memory);

                free(contenido);

                break;

            case ESCRIBIR_SWAP:

                leer_buffer(paquete->buffer, &nro_bloque, sizeof(uint32_t));

                uint32_t longitud;
                leer_buffer(paquete->buffer, &longitud, sizeof(uint32_t));
                
                contenido = malloc(longitud);
                
                leer_buffer(paquete->buffer, contenido, longitud);
                            
                if(escribir_archivo(nro_bloque, contenido, longitud)) {
                    a_enviar = crear_paquete(RESP_ESCRIBIR_SWAP_OK);

                    log_info(logger, )
                } else { 
                    a_enviar = crear_paquete(RESP_ESCRIBIR_SWAP_ERROR);
                }
                
                a_enviar->buffer = crear_buffer(sizeof(uint32_t));
                anadir_a_buffer(a_enviar-> buffer, &nro_bloque, sizeof(uint32_t));

                enviar_paquete(a_enviar, socket_kernel_memory);     
                free(contenido); 

                break;
            default:

                break;
            }

            liberar_paquete(paquete);
        }
    }
}


void finalizar_swap(){
    fclose(archivo);
    config_destroy(config);
    log_destroy(logger);
}