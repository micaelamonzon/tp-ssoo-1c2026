#include "proceso.h"

pthread_mutex_t mutex_lista_procesos;

void inicializar_lista_proceso(){
    lista_procesos = list_create();
    pthread_mutex_init(&mutex_lista_procesos, NULL);
}

t_proceso_memoria* crear_proceso(t_paquete *paquete){
    t_proceso_memoria *nuevo_proceso= malloc(sizeof(t_proceso_memoria));

    leer_buffer(paquete->buffer, &nuevo_proceso->pid, sizeof(uint32_t));
    leer_buffer_string(paquete->buffer, nuevo_proceso->path_instrucciones);
    nuevo_proceso->tabla_de_segmentos = list_create();

    return nuevo_proceso;
}

void agregar_proceso_lista(t_proceso_memoria* proceso){
    
    pthread_mutex_lock(&mutex_lista_procesos);
    list_add(lista_procesos, proceso);
    pthread_mutex_unlock(&mutex_lista_procesos);
}

t_proceso_memoria* buscar_proceso(int pid) {
    
    bool coincide_pid(void *proceso)
    {
        t_proceso_memoria *p = (t_proceso_memoria *)proceso;
        return p->pid == pid;
    }
    pthread_mutex_lock(&mutex_lista_procesos);
    t_proceso_memoria *proceso_encontrado = list_find(lista_procesos, coincide_pid);
    pthread_mutex_unlock(&mutex_lista_procesos);
    return proceso_encontrado;
}

void buscar_sig_instruccion(t_proceso_memoria* proceso, uint32_t pc, char* instruccion, int max_longitud_instruccion){
    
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
