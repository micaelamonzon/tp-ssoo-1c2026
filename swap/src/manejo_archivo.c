#include "manejo_archivo.h"

void iniciar_archivo(){
    archivo = fopen(file_path, "wb+");
    void* bloque_vacio = calloc(1, file_block_size);
    
    // Chequeo de que abrió bien el archivo
    if(archivo == NULL){
        log_error(logger, "Falló la apertura del archivo");
    }   

    // Inicializo el archivo vacío
    for(int i = 0; i < file_size/file_block_size ; i++){
        fwrite(bloque_vacio,file_block_size, 1, archivo);
    }

    free(bloque_vacio);

}

// Se le pasa un n+umero de Bloque a Modificar y una variable longitud dónde guardará la longitud de la cadena
void* leer_archivo(int nro_bloque, uint32_t* longitud){
    char* contenido_aux = malloc(file_block_size+1);

    contenido_aux[file_block_size] = '\0';
    
    fseek(archivo, nro_bloque * file_block_size, SEEK_SET);

    if(fread(contenido_aux, 1, file_block_size, archivo)==0){
        log_error(logger, "Falló la lectura del archivo");
        return NULL;
    }

    char* contenido = realloc(contenido_aux, strlen(contenido_aux));
    if(contenido == NULL){
        free(contenido_aux);
        return NULL;
    }
    *longitud = (uint32_t) strlen(contenido);
    
    return contenido ;

}

// La longitud es necesaria para chequear que le escritura haya sido exitosa
int escribir_archivo(int nro_bloque, char* contenido, uint32_t longitud){
    fseek(archivo, nro_bloque * file_block_size, SEEK_SET);

    if (fwrite(contenido, file_block_size, 1 , archivo)>longitud){
        log_error(logger, "Hubo un error al escribir el archivo");
        return 0;
    } 

    log_info(logger, "Bloque %d escrito correctamente", nro_bloque);
    return 1;

}