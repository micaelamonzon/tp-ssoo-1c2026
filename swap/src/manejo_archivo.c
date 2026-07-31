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

// Se le pasa un número de Bloque a Modificar y se recibe el contenido con el centinela final
/*void* leer_archivo(int nro_bloque){
    char* contenido_aux = malloc(file_block_size+1);

    contenido_aux[file_block_size] = '\0';
    
    fseek(archivo, nro_bloque * file_block_size, SEEK_SET);

    if(fread(contenido_aux, 1, file_block_size, archivo)==0){
        log_error(logger, "Falló la lectura del archivo");
        free(contenido_aux);
        return NULL;
    }

    int longitud = strlen(contenido_aux);
    char* contenido = realloc(contenido_aux, longitud+1);
    
    if(contenido == NULL){
        free(contenido_aux);
        return NULL;
    }
    
    *(contenido+longitud) = '\0';
    return contenido ;

}
*/

void* leer_archivo(int nro_bloque) {
    // 1. Usar calloc asegura que todos los bytes del bloque empiecen inicializados en 0x00
    void* contenido = calloc(1, file_block_size);
    if (contenido == NULL) {
        log_error(logger, "Error al asignar memoria para leer el bloque");
        return NULL;
    }

    fseek(archivo, nro_bloque * file_block_size, SEEK_SET);

    size_t bytes_leidos = fread(contenido, 1, file_block_size, archivo);

    // Si fread retorna 0 y hubo un error real de lectura o Fin de Archivo
    if (bytes_leidos == 0 && ferror(archivo)) {
        log_error(logger, "Falló la lectura del archivo de SWAP en el bloque %d", nro_bloque);
        free(contenido);
        return NULL;
    }

    // Retornamos el bloque completo de tamaño file_block_size
    return contenido;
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