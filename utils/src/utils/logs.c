#include "logs.h"

t_log* iniciar_logger(char* modulo)
{
    char* extension = ".log";
    //sizeof -> es para int, struc o t_log 
    char* nombre_archivo = malloc(strlen(modulo) + strlen(extension) + 1);

    if(nombre_archivo == NULL) {
      abort();
    }

    strcpy(nombre_archivo, modulo);
    strcat(nombre_archivo, extension);
	
    t_log* nuevo_logger = log_create(nombre_archivo, "LOGGER", 1, LOG_LEVEL_INFO);

    free(nombre_archivo);
	
    if(nuevo_logger == NULL) {
      abort();
    }
		
	  return nuevo_logger;
}