#include "liberar_kernel_memory.h"  

// Libera toda la memoria sobre la CPU enviada mediante un t_data_cpu*
void liberar_data_cpu(t_data_cpu* cpu){

    pthread_mutex_lock(&mutex_lista_cpus);
    list_remove_element(lista_data_cpus, cpu);
    free(cpu);
    pthread_mutex_unlock(&mutex_lista_cpus);
    
    
};

void liberar_lista_cpu(){
    pthread_mutex_lock(&mutex_lista_cpus); 
    list_destroy_and_destroy_elements(lista_data_cpus,free);
    lista_data_cpus = NULL;
    pthread_mutex_unlock(&mutex_lista_cpus); 

    pthread_mutex_destroy(&mutex_lista_cpus);    
}

void liberar_memory_stick(void* arg){
    t_data_memory_stick* memory = (t_data_memory_stick*) arg;

    free(memory->ip);
    free(memory->puerto);
    pthread_mutex_destroy(&memory->mutex_acceso_memory_stick);
    free(memory);
}

void liberar_lista_memory_stick(){

    pthread_mutex_lock(&mutex_lista_memory_sticks);
    list_destroy_and_destroy_elements(lista_data_memory_sticks, liberar_memory_stick);
    pthread_mutex_unlock(&mutex_lista_memory_sticks);

    pthread_mutex_destroy(&mutex_lista_memory_sticks);
}

void liberar_procesos(){
    pthread_mutex_lock(&mutex_lista_procesos);
    list_destroy_and_destroy_elements(lista_procesos, finalizar_proceso);
    pthread_mutex_unlock(&mutex_lista_procesos);

    pthread_mutex_destroy(&mutex_lista_procesos);
}

void liberar_estructuras_memoria(){
    pthread_mutex_lock(&mutex_tabla_huecos);
    list_destroy_and_destroy_elements(lista_huecos, free);
    pthread_mutex_unlock(&mutex_tabla_huecos);

    pthread_mutex_destroy(&mutex_tabla_huecos);

    pthread_mutex_lock(&mutex_mapa_segmentos);
    list_destroy_and_destroy_elements(lista_mapa_segmento, free);
    pthread_mutex_unlock(&mutex_mapa_segmentos);

    pthread_mutex_destroy(&mutex_mapa_segmentos);
}

void cerrar_socket_memory_stick(void* arg){
    t_data_memory_stick* memory = (t_data_memory_stick*) arg;
            if(memory->socket !=-1){
            shutdown(memory->socket, SHUT_RDWR);
        }
}

void finalizar_programa(){

    if(socket_kernel_memory!=1){
        shutdown(socket_kernel_memory, SHUT_RDWR);
    }

    if(socket_swap !=1){
        shutdown(socket_swap, SHUT_RDWR);
    }

    pthread_mutex_lock(&mutex_lista_memory_sticks);
    list_iterate(lista_data_memory_sticks, cerrar_socket_memory_stick);
    pthread_mutex_unlock(&mutex_lista_memory_sticks);

    liberar_lista_cpu();
    liberar_lista_memory_stick();
    liberar_procesos();
    liberar_estructuras_memoria();
    
    log_info(logger, "Se finaliza el programa.");
    
}
