#include "manejo_archivo.h"

void iniciar_archivo(){
    archivo = fopen(file_path, "wb+");
    void* bloque_vacio = calloc(1, file_block_size);
    
    // Inicializo el archivo vacío
    for(int i = 0; i < file_size/file_block_size ; i++){
        fwrite(bloque_vacio,file_block_size, 1, archivo);
    }

    // Chequeo de que abrió bien el archivo
    if(archivo == NULL){
        log_error(logger, "Falló la apertura del archivo");
    }

    free(bloque_vacio);

}

void* leer_archivo(int nro_bloque){
    char* contenido = malloc(file_block_size);
    fseek(archivo, nro_bloque * file_block_size, SEEK_SET);

    int i = 0;

    while(fread(contenido+i , 1, 1,  archivo) && i < file_block_size){
        i++;
        if(contenido[i]== '0/'){
            break;
        }
    }

    if (ferror(archivo)) {
        log_error(logger, "Error en la lectura de datos");

    }

    return contenido ;

}

void escribir_archivo(int nro_contenido, char* contenido){
    fseek(archivo, nro_bloque * file_block_size, SEEK_SET);

    fwrite(contenido, file_block_size, 1 , archivo);

    log_info(logger, "Bloque %d escrito")


}