#include "manejo_sticks.h"

void agregar_memory_stick(t_data_memory_stick* nuevo_ms, t_list* lista_data_memory_sticks) {
    uint32_t dir_inicio = 0;
    for(int i = 0; i < list_size(lista_data_memory_sticks); i++) {
        t_data_memory_stick* ms = list_get(lista_data_memory_sticks, i);
        dir_inicio += ms->tamano;
    }
    nuevo_ms->dir_inicio = dir_inicio;
    
    //Inicializamos el mutex propio de este Memory Stick
    pthread_mutex_init(&(nuevo_ms->mutex_acceso_memory_stick), NULL); 
    
    list_add(lista_data_memory_sticks, nuevo_ms);
}

t_data_memory_stick* obtener_memory_stick(uint32_t dir_fisica, t_list* lista_data_memory_sticks) {
    t_data_memory_stick* resultado = NULL;
    for(int i = 0; i < list_size(lista_data_memory_sticks); i++) {
        t_data_memory_stick* ms = list_get(lista_data_memory_sticks, i);
        if(dir_fisica >= ms->dir_inicio && dir_fisica < ms->dir_inicio + ms->tamano) {
            resultado = ms;
            break;
        }
    }
    return resultado;
}