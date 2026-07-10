#include "liberar_kernel_memory.h"  

void liberar_data_cpu(t_data_cpu* cpu){

    pthread_mutex_lock(&mutex_lista_cpus);
    list_remove_element(lista_data_cpus, cpu);
    pthread_mutex_unlock(&mutex_lista_cpus);
    
    pthread_detach(cpu->hilo_cpu);
    
    free(cpu);

};

void liberar_lista_cpu(){
    list_destroy_and_destroy_elements(lista_data_cpus,free);    
}

void liberar_lista_memory_stick(){
    list_destroy_and_destroy_elements(lista_data_memory_sticks, free);
}

void liberar

//TODO
void finalizar_programa(){
    liberar_lista_cpu();
    liberar_lista_memory_stick();

}