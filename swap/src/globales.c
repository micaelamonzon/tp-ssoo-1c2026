#include "globales.h"

// Archivo .bin
FILE* archivo;

//Config
t_config* config;
char* file_path;
uint32_t file_size;
uint32_t file_block_size;

// Logger
t_log* logger;
t_log_level log_level;

//Puertos Sockets
char* ip_kernel_memory;
char* puerto_kernel_memory;
int socket_kernel_memory;

//Hilo para atender servidor
pthread_t hilo_kernel_memory;