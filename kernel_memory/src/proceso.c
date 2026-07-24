#include "proceso.h"

void inicializar_lista_proceso(){
    lista_procesos = list_create();
    pthread_mutex_init(&mutex_lista_procesos, NULL);
}

t_proceso_memoria* crear_proceso(t_paquete *paquete){
    t_proceso_memoria *nuevo_proceso= malloc(sizeof(t_proceso_memoria));

    leer_buffer(paquete->buffer, &nuevo_proceso->pid, sizeof(uint32_t));

    //Lee el tamaño del path y lo guardo en la estructura del nuevo proceso
    nuevo_proceso->path_instrucciones = string_new();

    string_append(&(nuevo_proceso->path_instrucciones), path_instrucciones); // path instrucciones es una global de la carpeta donde stan las instrucciones
    
    char* char_aux = leer_buffer_string(paquete->buffer); // Para poder liberarlo después

    string_append(&(nuevo_proceso->path_instrucciones), char_aux);

    if(char_aux){
        free(char_aux);
    }

    // Ahora inicializamos los registros en 0
    inicializar_registros(nuevo_proceso);

    // Ahora crea la tabla de segmentos
    nuevo_proceso->tabla_de_segmentos = list_create();

    // Crea Mutex
    pthread_mutex_init(&nuevo_proceso->mutex_proceso, NULL);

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

int buscar_indice_proceso(int pid){
    t_list_iterator* iterador=list_iterator_create(lista_procesos);
    
    while (list_iterator_has_next(iterador)){
        t_proceso_memoria* proceso= list_iterator_next(iterador);
        if(proceso->pid==pid){
            int indice = list_iterator_index(iterador);
            list_iterator_destroy(iterador);
            return indice;
        }
    }
    list_iterator_destroy(iterador);
    return -1;
}

char* buscar_sig_instruccion(t_proceso_memoria* proceso, uint32_t pc, int max_longitud_instruccion){
    
    FILE* codigo = fopen(proceso->path_instrucciones , "r");
    if(codigo){
        char* instruccion = malloc(max_longitud_instruccion);
        if (instruccion == NULL) {
            fclose(codigo);
            return NULL;
        }

        for (int i = 0; i <= pc; i++) {
        if (fgets(instruccion, max_longitud_instruccion, codigo) == NULL) {
            // Si fgets devuelve NULL, llegamos al fin del archivo (EOF) antes del PC solicitado
            free(instruccion);
            fclose(codigo);

            log_error(logger, "Se recorrió hasta EOF y no encontró la siguiente instrucción");
            return NULL; 
        }
        }

        fclose(codigo);
        string_trim(&instruccion);

        log_debug(logger, "Se lee instrucción <%s>", instruccion);
        
        return instruccion;        
    }
    
    log_error(logger, "No se pudo abrir el archivo donde se encontraba el código." );
    return NULL; 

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
    char *ajustado = realloc(buffer, i + 1); //realocacion de memoria para que instruccion sea la longitud real que en archivo
    if (ajustado != NULL)
        buffer = ajustado; 

    return buffer;
}

void actualizar_contexto(t_proceso_memoria* proceso, t_paquete* paquete){
    t_registros_cpu* registros_actualizados= malloc(tamano_buffer_registros());
    leer_paquete_registros(paquete, registros_actualizados);

    pthread_mutex_lock(&mutex_lista_procesos);
    free(proceso->registros);
    proceso->registros = registros_actualizados;
    pthread_mutex_unlock(&mutex_lista_procesos);
}

uint32_t tamano_buffer_tabla_segmentos(t_proceso_memoria* proceso){
    return (uint32_t) list_size(proceso->tabla_de_segmentos)*tamanio_segmento();
}

void suspender_proceso(int pid){
    t_proceso_memoria* proceso_susp = buscar_proceso(pid);
    if(proceso_susp){
        t_list_iterator* iterador = list_iterator_create(proceso_susp->tabla_de_segmentos);
        while (list_iterator_has_next(iterador)){
            t_segmento* segmento = list_iterator_next(iterador);
            enviar_escritura_swap(segmento);
        }

        list_iterator_destroy(iterador);
        log_info(logger, "Se suspendió el proceso correctamente");
    } else{
        log_error(logger, "No existe tal proceso");
    }
}


void enviar_escritura_swap(t_segmento* segmento){
    if(segmento->ubicacion == MEMORIA){
        char* contenido = leer_de_memoria(segmento->base, segmento->tamano, lista_data_memory_sticks, &mutex_lista_memory_sticks);
        // Cuántos bloques necesito
        int bloques_necesarios = segmento->tamano / tamano_bloque_swap;

        uint32_t nro_bloque = obtener_nro_bloque_libre_swap(segmento->tamano);
                int nro_bloque_aux = obtener_nro_bloque_libre_swap(segmento->tamano);
        if(nro_bloque_aux == -1){
            log_error(logger, "No se encontró bloque libre contiguo en SWAP");
            return;
        }
        
        int nro_bloque_aux = obtener_nro_bloque_libre_swap(segmento->tamano);
        if(nro_bloque_aux == -1){
            log_error(logger, "No se encontró bloque libre contiguo en SWAP");
            return;
        }
        uint32_t nro_bloque = (uint32_t) nro_bloque_aux;
       
        char* cadena_aux;
        uint32_t confirmacion_bloque; 
        t_paquete* confirmacion;

        int bloque_resto = 0;

        for(int i = 0 ; i < bloques_necesarios; i++){
            cadena_aux = tomar_seccion_cadena(tamano_bloque_swap*i, (tamano_bloque_swap*(i+1)),contenido);
            escribir_bloque_swap(nro_bloque + i , cadena_aux);
            bloque_resto++;

            confirmacion = recibir_paquete(socket_swap);
            leer_buffer(confirmacion->buffer, &confirmacion_bloque, sizeof(uint32_t));
            if(nro_bloque == confirmacion_bloque){

                if(segmento->ubicacion == MEMORIA){
                    // Liberar espacio en memoria: TODO
                    // liberar hueco memoria
                    // liberar mapa de segmentos?

                    segmento->ubicacion = SWAP;
                    segmento->base = confirmacion_bloque;
                    
                }

            } else{
                log_error(logger, "Falló la escritura en SWAP");
                return;
            }
            
        }
        
        if( segmento->tamano % tamano_bloque_swap ){ // Si el resto no es cero se escribe un bloque más 
            bloque_resto++;
            cadena_aux = tomar_seccion_cadena(tamano_bloque_swap*(bloque_resto), (segmento->base + segmento->tamano - 1),contenido);
            escribir_bloque_swap(nro_bloque + bloque_resto , cadena_aux);
            
            confirmacion = recibir_paquete(socket_swap);
            leer_buffer(confirmacion->buffer, &confirmacion_bloque, sizeof(uint32_t));
            if(nro_bloque == confirmacion_bloque){

                if(segmento->ubicacion == MEMORIA){
                    segmento->ubicacion = SWAP;
                    segmento->base = confirmacion_bloque;
                }

            } else{
                log_error(logger, "Falló la escritura en SWAP");
                return;
            }
        }
        ocupar_bit_map(segmento->base, bloque_resto);
        log_info(logger, "Escritura exitosa");    
    }

}

char* tomar_seccion_cadena(int inicio, int final, char* cadena){
    char* cadena_cortada = malloc(sizeof(char)*(final-inicio+1));
    int i = inicio;
    int j = 0;
    while(i < final){
        cadena_cortada[j] = cadena[i];
        i++;
        j++;
    }
    cadena_cortada[final-inicio] = '\0';
    return cadena_cortada;
}

// Envia a SWAP para escribir un bloque
void escribir_bloque_swap(uint32_t nro_bloque, char* contenido){
    t_paquete* a_enviar = crear_paquete(ESCRIBIR_SWAP);
    a_enviar->buffer= crear_buffer(sizeof(uint32_t)*2 + sizeof(char)*(strlen(contenido)+1)); // Nro bloque, tamaño cadena, cadena
    anadir_a_buffer(a_enviar->buffer, &nro_bloque,sizeof(uint32_t));
    aniadir_buffer_string(a_enviar->buffer, contenido);
    free(contenido);
    enviar_paquete(a_enviar, socket_swap);
}

void enviar_solicitud_desuspension(){
    t_paquete* a_enviar = crear_paquete(DESUSP_PROCESO);
    enviar_paquete(a_enviar, socket_kernel_scheduler_notif);
}
