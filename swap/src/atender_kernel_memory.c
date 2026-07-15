#include "atender_kernel_memory.h"

void* atender_kernel_memory(void* args){

    while(1){
        prueba();

        t_paquete *paquete = recibir_paquete(socket_kernel_memory);

        if(paquete == NULL){
            log_error(logger, "Kernel Memory Desconectado. Se finaliza el proceso.");

            fclose(archivo);

            return NULL;
            break;
            

        } else {

            uint32_t nro_bloque;
            uint32_t tamano_contenido;
            char* contenido;
            t_paquete* a_enviar;

            switch (paquete->codigo_operacion)
            {
            case LEER_SWAP:

                leer_buffer(paquete->buffer, &nro_bloque, sizeof(uint32_t));
                contenido = leer_archivo(nro_bloque);
                tamano_contenido = strlen(contenido) +1;// Se le suma el 1 por el centinela final
                if(contenido){
                    a_enviar = crear_paquete(RESP_LEER_SWAP);
                    a_enviar->buffer = crear_buffer(sizeof(uint32_t)
                                                    + tamano_contenido); 
                    anadir_a_buffer(a_enviar->buffer, &tamano_contenido , sizeof(uint32_t));
                    anadir_a_buffer(a_enviar->buffer, contenido, tamano_contenido);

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
                    a_enviar->buffer = crear_buffer(sizeof(uint32_t));
                    anadir_a_buffer(a_enviar-> buffer, &nro_bloque, sizeof(uint32_t));
                    enviar_paquete(a_enviar, socket_kernel_memory);
                } else { 
                    a_enviar = crear_paquete(RESP_ESCRIBIR_SWAP_ERROR);
                }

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

void prueba(){
    uint32_t longitud;
    escribir_archivo(2, "A neverending midnaight suuuuun", 31);
    char* contenido = leer_archivo(2,&longitud);
    printf("%s",  contenido);
}