#include "liberar_kernel_memory.h"  

// Libera toda la memoria sobre la CPU enviada mediante un t_data_cpu*
void liberar_data_cpu(t_data_cpu* cpu){

    pthread_mutex_lock(&mutex_lista_cpus);
    list_remove_element(lista_data_cpus, cpu);
    pthread_mutex_unlock(&mutex_lista_cpus);
    
    free(cpu);
};

void liberar_lista_cpu(){
    pthread_mutex_lock(&mutex_lista_cpus); 
    list_destroy_and_destroy_elements(lista_data_cpus,free);
    pthread_mutex_unlock(&mutex_lista_cpus); 

    pthread_mutex_destroy(&mutex_lista_cpus);    
}

void liberar_lista_memory_stick(){
    pthread_mutex_lock(&mutex_lista_procesos);
    list_destroy_and_destroy_elements(lista_data_memory_sticks, free);
    pthread_mutex_unlock(&mutex_lista_procesos);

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

void finalizar_programa(){
    liberar_lista_cpu();
    liberar_lista_memory_stick();
    liberar_procesos();
    liberar_estructuras_memoria();
    free(allocation_strategy);
    sem_destroy(&finalizar);
    pthread_mutex_destroy(&mutex_contador_clientes);
    
}
