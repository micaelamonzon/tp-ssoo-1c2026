#include "liberar_kernel_memory.h"  

// Libera toda la memoria sobre la CPU enviada mediante un t_data_cpu*
void liberar_data_cpu(t_data_cpu* cpu){

    pthread_mutex_lock(&mutex_lista_cpus);
    list_remove_element(lista_data_cpus, cpu);
    pthread_mutex_unlock(&mutex_lista_cpus);
    
    free(cpu);
    

};

void liberar_lista_cpu(){
    list_destroy_and_destroy_elements(lista_data_cpus,free);
    pthread_mutex_destroy(&mutex_lista_cpus);    
}

void liberar_lista_memory_stick(){
    list_destroy_and_destroy_elements(lista_data_memory_sticks, free);
    pthread_mutex_destroy(&mutex_lista_memory_sticks);
}

// TODO
void liberar_procesos(){

    pthread_mutex_destroy(&mutex_lista_procesos);
}

// TODO
void liberar_estructuras_memoria(){
    

}

//TODO
void finalizar_programa(){
    liberar_lista_cpu();
    liberar_lista_memory_stick();
    // DUDA free(allocation_strategy);
    sem_destroy(&finalizar);
    pthread_mutex_destroy(&mutex_contador_clientes);
    
}