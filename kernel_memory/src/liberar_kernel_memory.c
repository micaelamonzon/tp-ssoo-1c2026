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
}

void liberar_lista_memory_stick(){
    list_destroy_and_destroy_elements(lista_data_memory_sticks, free);
}

void liberar

//TODO
void finalizar_programa(){
    sistema_finalizado = true;
    liberar_lista_cpu();
    liberar_lista_memory_stick();

}