#include "logs.h"

t_log *iniciar_logger(char *nombre_modulo)
{
  char *extension = ".log";
  char nombre_archivo[32];

  if (nombre_archivo == NULL)
  {
    abort();
  }

  // Parte no original !  
  if (sizeof(nombre_archivo) < strlen(nombre_modulo) + 1)
  { /* +1 is for null character */
    fprintf(stderr, "El nombre '%s' es muy largo\n", nombre_modulo);
    abort();
  }

  strncpy(nombre_archivo, nombre_modulo, sizeof(nombre_archivo));

  if (sizeof(nombre_archivo) < (strlen(nombre_archivo) + strlen(extension) + 1))
  {
    fprintf(stderr, "El tamaño final del nombre del archivo es demasiado largo.!\n");
    abort();
  }

  strncat(nombre_archivo, extension, (sizeof(nombre_archivo) - strlen(nombre_archivo)));

  printf("Filename is %s\n", nombre_archivo); // BORRAR SACAR LUEGO DE TEST TODO

  // Crédictos: https://stackoverflow.com/questions/2218290/concatenate-char-array-in-c

  t_log *nuevo_logger = log_create(nombre_archivo, "LOGGER", 1, LOG_LEVEL_INFO);


  if (nuevo_logger == NULL)
  {
    printf("No se pudo crear el logger.");
    abort();
  }

  return nuevo_logger;
}