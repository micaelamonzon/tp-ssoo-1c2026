#ifndef MAIN_H
#define MAIN_H

#include "atender_servidores.h"
#include <utils/cliente.h>
#include <utils/mensajes.h>
#include <stdlib.h>
#include "ciclo.h"


//Configs
t_config* config;
t_log_level log_level;

void obtenerConfig(char*);

#endif