#include <utils/logs.h>

t_log* iniciar_logger(char* modulo)
{
    char* extension = ".log"; // Está mal??
    char* nombre_archivo = malloc(sizeof(modulo) + sizeof(extension));

    *nombre_archivo = strcat(nombre_archivo, extension);
	
    t_log* nuevo_logger = log_create("tp0.log", "LOGGER", 1, LOG_LEVEL_INFO);
	
    if (nuevo_logger==NULL)
		abort();
	return nuevo_logger;
}