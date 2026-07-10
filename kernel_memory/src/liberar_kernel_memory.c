#include "liberar_kernel_memory.h"  

void liberar_data_cpu(t_data_cpu* cpu){

    pthread_mutex_lock(&mutex_lista_cpus);
    list_remove_element(lista_data_cpus, cpu);
    pthread_mutex_unlock(&mutex_lista_cpus);
    
    pthread_detach(cpu->hilo_cpu);
    
    free(cpu);

};

void liberar_lista_cpu(){

}

void liberar_lista_memory_stick(){
    
}