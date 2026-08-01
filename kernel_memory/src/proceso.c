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

    string_append(&(nuevo_proceso->path_instrucciones), script_basepath); // script_basepath es una global de la carpeta donde stan las instrucciones
    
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

        pthread_mutex_lock(&proceso_susp->mutex_proceso);

        log_debug(logger, "Se comienza a suspender el proceso que tiene %d cantidad de segmentos", list_size(proceso_susp->tabla_de_segmentos));
        
        t_list_iterator* iterador = list_iterator_create(proceso_susp->tabla_de_segmentos);
        while (list_iterator_has_next(iterador)){
            t_segmento* segmento = list_iterator_next(iterador);
            enviar_escritura_swap(segmento);
            log_debug(logger, "Se Suspendió 1 segmento");
        }

        list_iterator_destroy(iterador);

        pthread_mutex_unlock(&proceso_susp->mutex_proceso);

        log_info(logger, "Se suspendió el proceso correctamente");

    } else{
        log_error(logger, "Intento de suspensión: No existe el proceso.");
    }
}


void enviar_escritura_swap(t_segmento* segmento){
    
    if(segmento->ubicacion == MEMORIA){
        log_debug(logger, "Iniciando escritura a SWAP - segmento base=%u tamano=%u", segmento->base, segmento->tamano);
    
        void* contenido = leer_de_memoria(segmento->base, segmento->tamano, lista_data_memory_sticks, &mutex_lista_memory_sticks);
        if (contenido == NULL) {
            log_error(logger, "No se pudo leer el contenido de memoria para el segmento base=%u", segmento->base);
            return;
        }

        int bloques_necesarios = segmento->tamano / tamano_bloque_swap;
        if(segmento->tamano % tamano_bloque_swap)
            bloques_necesarios++;

        int nro_bloque_aux = obtener_nro_bloque_libre_swap(bloques_necesarios);

        if(nro_bloque_aux == -1){
            log_error(logger, "No se encontró bloque libre contiguo en SWAP");
            free(contenido);
            return;
        }

        uint32_t nro_bloque = (uint32_t) nro_bloque_aux;


        log_debug(logger, "Necesito %d bloques de swap para el segmento (tamano_bloque_swap=%u, nro_bloque_inicial=%u)",
                   bloques_necesarios, tamano_bloque_swap, nro_bloque);

        
        unsigned char* cadena_aux;
        uint32_t confirmacion_bloque;
        t_paquete* confirmacion;

        for(int i = 0 ; i < bloques_necesarios; i++){
            int tamano_este_bloque;

            if(i == bloques_necesarios-1){
                cadena_aux = tomar_seccion_cadena(tamano_bloque_swap*i, segmento->tamano - 1, (unsigned char*) contenido);
                tamano_este_bloque = segmento->tamano - tamano_bloque_swap*i;
            } else {
                cadena_aux = tomar_seccion_cadena(tamano_bloque_swap*i, (tamano_bloque_swap*(i+1)-1), (unsigned char*) contenido);
                tamano_este_bloque = tamano_bloque_swap;
            }

            log_debug(logger, "Bloque %d/%d -> nro_bloque=%u, tamano_a_enviar=%d",
                       i+1, bloques_necesarios, nro_bloque + i, tamano_este_bloque);

            pthread_mutex_lock(&mutex_socket_swap);

            log_debug(logger, "Enviando bloque %u a SWAP...", nro_bloque + i);
            escribir_bloque_swap(nro_bloque + i, cadena_aux, tamano_este_bloque);
            log_debug(logger, "Bloque %u enviado, esperando confirmación...", nro_bloque + i);

            confirmacion = recibir_paquete(socket_swap);

            pthread_mutex_unlock(&mutex_socket_swap);

            if (confirmacion == NULL) {
                log_error(logger, "Se perdió la conexión con SWAP esperando confirmación del bloque %u", nro_bloque + i);
                free(cadena_aux);
                free(contenido);
            
                return;
            }

     
            leer_buffer(confirmacion->buffer, &confirmacion_bloque, sizeof(uint32_t));
            log_debug(logger, "Confirmación recibida: bloque=%u (esperado=%u)", confirmacion_bloque, nro_bloque + i);

            if(nro_bloque + i == confirmacion_bloque){
                if(confirmacion->codigo_operacion == RESP_ESCRIBIR_SWAP_OK){
                    log_debug(logger, "Bloque %u escrito correctamente en SWAP", confirmacion_bloque);
                } else {
                    log_debug(logger, "Hubo un error al tratar de escribir al bloque %u en SWAP", confirmacion_bloque);
                }

            } else {
                log_error(logger, "Falló la escritura en SWAP: esperaba bloque %u, llegó %u", nro_bloque + i, confirmacion_bloque);
                liberar_paquete(confirmacion);
                free(contenido);
                free(cadena_aux);
                return;
            }

            liberar_paquete(confirmacion);
        }

        segmento->ubicacion = SWAP;
        segmento->base = nro_bloque;

        ocupar_bit_map(nro_bloque, bloques_necesarios);
        free(contenido);
        log_info(logger, "Escritura exitosa - segmento ahora en SWAP, base=%u, bloques=%d", nro_bloque, bloques_necesarios);
    } else {
        log_debug(logger,  "Ese proceso ya está en SWAP");
    }
}

unsigned char* tomar_seccion_cadena(int inicio, int final, unsigned char* cadena){
    unsigned char* cadena_cortada = malloc(sizeof(char)*(final-inicio+1));
    int i = inicio;
    int j = 0;
    while(i <= final){
        cadena_cortada[j] = cadena[i];
        i++;
        j++;
    }
    return cadena_cortada;
}

// Envia a SWAP para escribir un bloque
void escribir_bloque_swap(uint32_t nro_bloque, void* contenido, uint32_t tamano){
    
    t_paquete* a_enviar = crear_paquete(ESCRIBIR_SWAP);
    a_enviar->buffer= crear_buffer(sizeof(uint32_t)*2 + sizeof(char)*tamano); // Nro bloque, tamaño cadena, cadena
    anadir_a_buffer(a_enviar->buffer, &nro_bloque,sizeof(uint32_t));
    anadir_a_buffer(a_enviar->buffer, &tamano,sizeof(uint32_t));
    anadir_a_buffer(a_enviar->buffer, contenido,sizeof(char)*tamano);
    enviar_paquete(a_enviar, socket_swap);
    free(contenido);
}

void enviar_solicitud_desuspension(){
    
    t_paquete* a_enviar = crear_paquete(MEMORIA_DISPONIBLE);
    enviar_paquete(a_enviar, socket_kernel_scheduler_notif);
}
