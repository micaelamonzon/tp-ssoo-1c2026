#include "proceso.h"


t_proceso_kernel_memory* crear_proceso(t_paquete *paquete){
    t_proceso_kernel_memory *nuevo_proceso= malloc(sizeof(t_proceso_kernel_memory));

    leer_buffer(paquete->buffer, &nuevo_proceso->pid, sizeof(uint32_t));
    leer_buffer_string(paquete->buffer, nuevo_proceso->path_instrucciones);
    
    // TODO Leer path 

    return nuevo_proceso;
}

t_proceso_kernel_memory* buscar_proceso(int pid) {
    
    /*bool coincide_pid(void *proceso)
    {
        t_proceso_kernel_memory *p = (t_proceso_kernel_memory *)proceso;
        return p->pid == pid;
    }*/
    pthread_mutex_lock(&mutex_lista_procesos);
    t_proceso_kernel_memory *proceso_encontrado = list_get(lista_procesos, pid);
    pthread_mutex_unlock(&mutex_lista_procesos);
    return proceso_encontrado;
}

void buscar_sig_instruccion(t_proceso_kernel_memory* proceso, uint32_t pc, char* instruccion, int max_longitud_instruccion){
    
    FILE* codigo =fopen(proceso->path_instrucciones , "r");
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

    while ((caracter = fgetc(codigo)) != '\n' && !feof(codigo)){
        buffer[i] = caracter;
        i++;
    }
    buffer[i] = '\0';
    return buffer;
}
