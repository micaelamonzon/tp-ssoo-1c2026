#include "proceso.h"

void inicializar_lista_proceso(){
    lista_procesos = list_create();
    pthread_mutex_init(&mutex_lista_procesos, NULL);
}
t_proceso_memoria* crear_proceso(t_paquete *paquete){
    t_proceso_memoria *nuevo_proceso = malloc(sizeof(t_proceso_memoria));

    leer_buffer(paquete->buffer, &nuevo_proceso->pid, sizeof(uint32_t));

    // Primero leo el largo del path
    uint32_t largo_path;
    leer_buffer(paquete->buffer, &largo_path, sizeof(uint32_t));

    // Reservo memoria del tamaño exacto y ahí sí leo el string
    nuevo_proceso->path_instrucciones = malloc(largo_path);
    leer_buffer(paquete->buffer, nuevo_proceso->path_instrucciones, largo_path);

    // Ahora inicializamos los registros en 0
    inicializar_registros(nuevo_proceso);

    // Ahora crea la tabla de segmentos
    nuevo_proceso->tabla_de_segmentos = list_create();

    return nuevo_proceso;
}

void inicializar_registros(t_proceso_memoria* proceso){
    proceso->registros = malloc(sizeof(t_registros_cpu));
    proceso->registros->pc = 0;
    proceso->registros->ax = 0;
    proceso->registros->bx = 0;
    proceso->registros->cx = 0;
    proceso->registros->dx = 0;
    proceso->registros->eax = 0;
    proceso->registros->ebx = 0;
    proceso->registros->ecx = 0;
    proceso->registros->edx = 0;
    proceso->registros->si = 0;
    proceso->registros->di = 0;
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

void actualizar_contexto(t_proceso_memoria* proceso, t_paquete* paquete){
    t_registros_cpu* registros_actualizados= malloc(tamano_buffer_registros());

    pthread_mutex_lock(&mutex_lista_procesos);
    free(proceso->registros);
    pthread_mutex_unlock(&mutex_lista_procesos);
    
    leer_paquete_registros(paquete, registros_actualizados);
    proceso->registros = registros_actualizados;
}

int tamano_buffer_tabla_segmentos(t_proceso_memoria* proceso){
    return list_size(proceso->tabla_de_segmentos)*tamanio_segmento();
}