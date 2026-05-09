#ifndef MAIN_H_
#define MAIN_H_

#include <utils/cliente.h>
#include <utils/server.h>
#include <string.h>
#include <utils/mensajes.h>

t_config* config;
t_log* logger;
t_log_level log_level;
char* ip_kernel_memory;
char* puerto_kernel_memory;
char* ip_kernel_scheduler;
char* puerto_kernel_scheduler;

int socket_cpu;
int socket_servidor_ks;

void obtenerConfig();
void conexion_cpu();

void* atender_cliente(void* arg);
//int socket_cpu;
int socket_servidor_ks;

pthread_mutex_t mutex_cola_new;
pthread_mutex_t mutex_cola_ready;
sem_t sem_procesos_en_new;
sem_t sem_procesos_en_ready;

typedef enum{
    NEW,
    READY,
    EXEC,
    BLOCK,
    SUSP_READY,
    SUSP_BLOCK,
    EXIT_ESTADO
} t_estado;

typedef struct {
    uint32_t PC;
    uint8_t AX, BX, CX, DX;
    uint32_t EAX, EBX, ECX, EDX, SI, DI;
} t_registros_cpu;

// PROCESO
typedef struct{
    uint32_t pid; // ID
    uint32_t prioridad;
    t_registros_cpu registros;
    char* path_instrucciones; 
    t_estado estado;
}t_pcb;

t_list* cola_new;
t_list* cola_ready;
t_list* cola_exec;
t_list* cola_block;
t_list* cola_susp_ready;
t_list* cola_susp_block;
t_list* cola_exit;


void obtenerConfig();
//void conexion_cpu();
//void conexion_io();
void inicializar_planificador();
void* atender_conexion(void* arg);
void  atender_cpu(int socket, int32_t id_cpu);
void  atender_io(int socket, t_tipo_io tipo);
void inicializar_planificador();
t_pcb* crear_pcb(char* path, uint32_t prioridad, uint32_t pid);
void planificador_largo_plazo();


#endif