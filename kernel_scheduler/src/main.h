#ifndef MAIN_H_
#define MAIN_H_


#include <string.h>
#include <semaphore.h>
#include <time.h> 
#include <utils/cliente.h>
#include <utils/server.h>
#include <utils/mensajes.h>
#include <utils/contexto.h>

sem_t sem_procesos_en_new;
sem_t sem_procesos_en_ready;
pthread_mutex_t mutex_cola_block;
pthread_mutex_t mutex_lista_cpus;
pthread_mutex_t mutex_siguiente_pid;
sem_t sem_cpus_libres;


t_config* config;
t_log* logger;
t_log_level log_level;
char* ip_kernel_memory;
char* puerto_kernel_memory;
char* ip_kernel_scheduler;
char* puerto_kernel_scheduler;
char* algoritmo_planificacion;
int rr_quantum;
char* preemption_str;
bool queue_preemption;
char** algoritmos_por_cola;
int cantidad_colas;
int suspension_timeout;

int socket_servidor_ks;
int socket_kernel_memory_notif; 
int socket_kernel_memory;
pthread_mutex_t mutex_socket_km; 

uint32_t siguiente_pid;

pthread_mutex_t mutex_cola_new;
pthread_mutex_t mutex_cola_ready;
pthread_mutex_t mutex_cola_exit;

t_list* cola_new;
t_list* cola_ready; 
// colas multinivel:
t_list** colas_ready_multinivel;
t_list* cola_exec;
t_list* cola_block;
t_list* cola_susp_ready;
t_list* cola_susp_block;
t_list* cola_exit;

pthread_mutex_t mutex_cola_susp_ready;
pthread_mutex_t mutex_cola_susp_block; 
sem_t sem_memoria_disponible;  

volatile bool sistema_finalizado;
pthread_mutex_t mutex_sistema_finalizado;
volatile bool km_desconectado_en_desuspension;

//-----
typedef struct{
    uint32_t pid; // ID
    uint32_t prioridad;
    uint32_t prioridad_original;
    t_registros_cpu registros;
    char* path_instrucciones; 
    t_estado estado;
    struct timespec momento_suspension;
    int refs;                       // cuántos "dueños" tienen un puntero vivo a este pcb
    pthread_mutex_t mutex_refs;      // protege refs
}t_pcb;
typedef struct {
    int32_t id_cpu;
    int socket;
    bool ocupado;
    t_pcb* proceso_actual;
    pthread_mutex_t mutex_estado; // protege ocupado y proceso_actual
    int refs;                     // cuántos "dueños" tienen un puntero vivo a esta CPU
    pthread_mutex_t mutex_refs;   // protege refs
} t_cpu;

typedef struct {
    t_pcb* pcb;
    t_cpu* cpu;
} t_args_timer; // QUANTUM

typedef struct {
    t_pcb* pcb;
} t_args_susp; 

typedef enum { 
    DESBLOQUEO_A_READY,
    DESBLOQUEO_A_SUSP_READY
} t_resultado_desbloqueo;

t_list* lista_cpus;       // todas las CPUs conectadas
t_list* lista_cpus_libres;
// Manejo de MUTEXES
typedef struct {
    char* nombre;             // "MUTEX_1", "MUTEX_2", etc. (viene del script)
    bool ocupado;           
    uint32_t owner_pid;       // PID de quien lo tiene tomado (-1 si está libre)
    t_list* cola_bloqueados;  // lista de procesos esperando este mutex
} t_kernel_mutex;

typedef struct {
    int socket;
    t_tipo_io tipo;
    bool ocupada;
    t_paquete* respuesta_pendiente; 
    sem_t sem_respuesta;
} t_io;

typedef struct {
    t_pcb* pcb;  // el proceso que está haciendo IO
    t_io*  io;   // el módulo IO que lo está atendiendo
    uint32_t direccion; // fisica
    uint32_t tamano; 
} t_args_io;

t_list* lista_ios;
pthread_mutex_t mutex_lista_ios;

// ----- PEDIDOS DE IO PENDIENTES -----
// Cuando todas las IO de un tipo están ocupadas, el pedido NO se descarta:
// se encola acá y se despacha apenas se libera una IO de ese tipo
// (al finalizar otra IO, o al conectarse una nueva).
typedef struct {
    t_pcb* pcb;
    uint32_t tiempo_ms;
} t_pedido_sleep;

typedef struct {
    t_pcb* pcb;
    uint32_t direccion; // fisica
    uint32_t tamano;
} t_pedido_stdin;

typedef struct {
    t_pcb* pcb;
    uint32_t tamanio;
    void* contenido; // bytes ya leídos desde Kernel Memory, listos para imprimir
} t_pedido_stdout;

t_list* cola_sleep_pendientes;
t_list* cola_stdin_pendientes;
t_list* cola_stdout_pendientes;
pthread_mutex_t mutex_cola_sleep_pendientes;
pthread_mutex_t mutex_cola_stdin_pendientes;
pthread_mutex_t mutex_cola_stdout_pendientes;

t_list* lista_mutex;
pthread_mutex_t mutex_lista_mutex;

// COMPACTACION -------------
bool compactacion_en_curso;
pthread_mutex_t mutex_compactacion;
pthread_cond_t cond_compactacion;

int cpus_desalojadas_confirmadas;
int cpus_ocupadas_al_compactar;
pthread_mutex_t mutex_desalojo_confirmado;
pthread_cond_t cond_desalojo_confirmado;

//-----
void obtenerConfig(char*);
void* atender_conexion(void* arg);
void  atender_cpu(int socket, int32_t id_cpu);
void enviar_init_proc_a_memory(t_pcb* pcb, char* path);
void destruir_cpu(t_cpu* cpu);
void cpu_retain(t_cpu* cpu);
void cpu_release(t_cpu* cpu);
void  atender_io(int socket, t_tipo_io tipo);
void inicializar_planificador();
t_pcb* crear_pcb(char* path, uint32_t prioridad, uint32_t pid);
void* planificador_largo_plazo(void* arg);
void gestionar_compactacion(t_cpu* cpu_solicitante);
void gestionar_mem_alloc(t_pcb* pcb, t_cpu* cpu, uint32_t id_segmento, uint32_t tamano);
void gestionar_mem_free(t_pcb* pcb, t_cpu* cpu, uint32_t id_segmento);


void* planificador_corto_plazo(void* arg);
t_pcb* seleccionar_proceso();
char* estado_to_string(t_estado estado);

t_cpu* obtener_cpu_libre();
void despachar_proceso(t_pcb* pcb, t_cpu* cpu);
void lanzar_timer_quantum(t_pcb* pcb, t_cpu* cpu);
void* timer_quantum(void* arg);

void agregar_a_ready(t_pcb* pcb);
void verificar_desalojo_por_prioridad(t_pcb* pcb_nuevo);
t_pcb* seleccionar_proceso_cmn();

// syscalls que no bloquean al proceso (INIT_PROC, MUTEX_CREATE,
// MUTEX_UNLOCK, MUTEX_LOCK exitoso): liberan la CPU y reencolan
// el proceso en READY para que compita en el corto plazo, en vez
// de forzarlo de nuevo a la misma CPU.
void liberar_cpu_y_reencolar(t_pcb* pcb, t_cpu* cpu);
bool km_desconectado = false;

void notificar_fin_proceso_a_km(uint32_t pid);
bool comparar_prioridad(void* a, void* b);
//------- BSOD --------
void* escuchar_kernel_memory(void* arg);
bool sistema_esta_finalizado(void);
bool km_esta_desconectado(void);
void ejecutar_BSOD();
void finalizar_procesos();
void finalizar_pcb(void*elemento);
void desconectar_cpus();
void destruir_pcb(void* elemento);
void pcb_retain(t_pcb* pcb);
void pcb_release(t_pcb* pcb);
void finalizar_pcb_bsod(void* elemento);

// ---- MUTEX --------
void ejecutar_mutex_lock(t_pcb* pcb, t_cpu* cpu, char* nombre);
void ejecutar_mutex_unlock(t_pcb* pcb, char* nombre);
void ejecutar_mutex_create(t_pcb* pcb, char* nombre);
t_kernel_mutex* buscar_mutex(char* nombre);
void liberar_mutexes_de_proceso(t_pcb* pcb);
void destruir_mutex(void* elemento);
t_pcb* buscar_pcb_por_pid(uint32_t pid);

// ----- MANEJO IO EN SCHEDULER
void gestionar_io_sleep(t_pcb* pcb, t_cpu* cpu, uint32_t tiempo_ms);
t_io* buscar_io_libre(t_tipo_io tipo);
void* esperar_fin_io(void* arg);
void gestionar_io_stdin(t_pcb* pcb, t_cpu* cpu, uint32_t direccion, uint32_t tamano);
void* esperar_fin_io_stdin(void* arg);
void gestionar_io_stdout(t_pcb* pcb, t_cpu* cpu, uint32_t direccion, uint32_t tamanio);

// Cuando no hay IO libre, el pedido se encola en vez de perderse.
// Estas funciones intentan destrabar la cola correspondiente apenas
// hay una IO de ese tipo disponible (se llaman al encolar un pedido
// nuevo y también cuando una IO termina o se conecta una nueva).
void intentar_despachar_io(t_tipo_io tipo);
void intentar_despachar_sleep(void);
void intentar_despachar_stdin(void);
void intentar_despachar_stdout(void);

void handshake(int socket);
void handshake_notif(int socket);

t_list* cola_mem_alloc_pendientes;
pthread_mutex_t mutex_cola_mem_alloc_pendientes;
void finalizar_por_desconexion_km();
static const char* motivo_finalizacion_sistema = "BSOD";
typedef struct {
    t_pcb* pcb;
    uint32_t id_segmento;
    uint32_t tamano;
} t_pedido_mem_alloc;

// ----- PLANIFICACION DE MEDIANO PLAZO 
void iniciar_timer_suspension(t_pcb* pcb);
void* timer_suspension(void* arg);
t_resultado_desbloqueo desbloquear_proceso(t_pcb* pcb);
void* planificador_mediano_plazo(void* arg);
void intentar_desuspender_procesos();
bool comparar_por_prioridad_y_antiguedad(void* p1, void* p2);
bool solicitar_suspension_a_memoria(t_pcb* pcb);
// bool solicitar_desuspension_a_memoria(t_pcb* pcb);

typedef enum {
    DESUSP_OK,
    DESUSP_SIN_MEMORIA,
    DESUSP_REQUIERE_COMPACTACION,
    DESUSP_KM_DESCONECTADO
} t_resultado_intento_desusp;


t_resultado_intento_desusp solicitar_desuspension_a_memoria(t_pcb* pcb);


#endif