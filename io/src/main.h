#ifndef MAIN_H
#define MAIN_H

#include <utils/cliente.h>
#include <utils/mensajes.h>

t_config* config;
t_log* logger;
t_log_level log_level;
char* ip_kernel_scheduler;
char* puerto_kernel_scheduler;

t_tipo_io tipo_io;        // SLEEP, STDIN o STDOUT
int socket_scheduler;
int32_t id_io;

void obtenerConfig();
void handshake_scheduler();
void atender_scheduler();  // Loop principal, espera trabajo del Scheduler
void conexion_kernel_scheduler();

void ejecutar_sleep(t_paquete* paquete);
void ejecutar_stdin(t_paquete* paquete);
void ejecutar_stdout(t_paquete* paquete);

#endif