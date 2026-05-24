#ifndef MEMORY_H_
#define MEMORY_H_

#include <utils/server.h> 
#include <utils/contexto.h>
#include <utils/mensajes.h>
#include "atender_clientes.h"
#include "proceso.h"

typedef struct{
    uint32_t pid;
    //t_direccion_fisica direccion_fisica;
    //uint32_t bytes_a_lee;
} t_mensaje_memoria;

#endif