#include "proceso.h"

/*
t_proceso_kernel_memory* crear_proceso(t_paquete *paquete){
    t_proceso_kernel_memory *nuevo_proceso= malloc(sizeof(t_proceso_kernel_memory));
    nuevo_proceso->tamanio=0;

    leer_buffer(paquete->buffer, &nuevo_proceso->pid, sizeof(uint32_t));
    //TODO
    leer_buffer_string(paquete->buffer, nuevo_proceso->path_instrucciones);
    return nuevo_proceso;
}*/
t_proceso_kernel_memory* buscar_proceso(int pid) {
    
    bool coincide_pid(void *proceso)
    {
        t_proceso_kernel_memory *p = (t_proceso_kernel_memory *)proceso;
        return p->pid == pid;
    }

    t_proceso_kernel_memory *proceso_encontrado = list_find(lista_procesos, coincide_pid);
    return proceso_encontrado;
}

void buscar_sig_instruccion(t_proceso_kernel_memory* proceso, uint32_t pc, char* instruccion, char* path_instrucciones, int max_longitud_instruccion){
    char* ruta= string_new();
    string_append(&ruta, path_instrucciones);
    string_append(&ruta, proceso->path_instrucciones);
    FILE* codigo =fopen( ruta , "r");
    fseek(codigo, pc, SEEK_CUR);
    instruccion = leer_instruccion(codigo, max_longitud_instruccion);
    if(string_is_empty(instruccion)){
        //deberia pasarle una instruccion que indique que termino el codigo a ejecutar?
    }
    // FALTA modificar pc de proceso 
    fclose(codigo);
}

char* leer_instruccion(FILE* codigo, int max_longitud_instruccion){
    int capacidad = max_longitud_instruccion;
    int i = 0;
    int caracter;
    char *buffer = malloc(capacidad);

    if (buffer == NULL)
        return NULL;

    while ((caracter = fgetc(codigo)) != '\n' && !feof(codigo))
    {
        buffer[i] = caracter;
        i++;
    }
    buffer[i] = '\0';
    return buffer;
}
