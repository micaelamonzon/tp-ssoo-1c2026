#include "main.h"


t_log* logger;
// Kernel Memory es Servidor
int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        fprintf(stderr, "No se indicó el archivo de Configuración.\n");
        return EXIT_FAILURE;
    }
    
    obtenerConfig(argv[1]);

    logger = log_create("kernel_memory.log", "KERNEL_MEMORY", 1, log_level);

    // Inicio Servidor
    socket_kernel_memory = iniciar_servidor(ip_kernel_memory, puerto_kernel_memory);
    if (socket_kernel_memory == -1){
        fprintf(stderr, "Hubo un error al iniciar el servidor.\n");
        return EXIT_FAILURE;
    }
    log_info(logger, "Se inició el servidor");

    lista_data_memory_sticks = list_create();
    lista_data_cpus = list_create();
    total_memoria =0;

    // Thread que se encarga de las conexiones
    pthread_create(&hilo_clientes, NULL, identificar_clientes, NULL);
    pthread_join(hilo_clientes,NULL);

    if(cliente != 1) {
        int cod_op = recibir_operacion(cliente);
        log_info(logger, "Operacion recibida: %d", cod_op);
    }
    log_destroy(logger);

    return 0;
}

void obtenerConfig(char *path)
{
    config = config_create(path);
    puerto_kernel_memory = config_get_string_value(config, "PUERTO_KERNEL_MEMORY");
    log_level = log_level_from_string(config_get_string_value(config, "LOG_LEVEL"));
    ip_kernel_memory = config_get_string_value(config, "IP_KERNEL_MEMORY");
}

//ESTO ES DE PRUEBA
void identificar_cliente(int socket_cliente) {
    t_paquete* paquete = recibir_paquete(socket_cliente);
    switch(paquete->codigo_operacion) {

        case MEMORY_STICK_HANDSHAKE: {
            int32_t tam_memoria;
            leer_buffer(paquete->buffer, &tam_memoria, sizeof(int32_t));
            log_info(logger,"## Memory Stick conectada con %d bytes", tam_memoria);

            break;
        }

        case CPU_HANDSHAKE: {
            int32_t id_cpu;
            leer_buffer(paquete->buffer, &id_cpu, sizeof(int32_t));
            log_info(logger, "## CPU %d Conectada", id_cpu);

            break;
        }
        //NO esta terminado porque no vimos manejo de memoria
        case CREAR_PROCESO: { 
            t_proceso_kernel_memory* nuevo_proceso= crear_proceso(paquete);
            agregar_proceso_lista(nuevo_proceso);

            log_info(logger, "## PID %d - Proceso Creado", nuevo_proceso->pid);
            break;
        }
        case SIG_INSTRUCCION: {
            uint32_t pid;
            uint32_t pc;
            leer_buffer(paquete->buffer, &pid, sizeof(int32_t));
            leer_buffer(paquete->buffer, &pc, sizeof(int32_t));

            //TODO
            t_proceso_kernel_memory* proceso= buscar_proceso(pid);
            char* instruccion = string_new();
            //TODO
            buscar_sig_instruccion(proceso, pc, instruccion);

            if (instruccion == NULL){
                //si no quedan mas instrucciones se tendria que enviar algo al cpu
                break;
            }
            t_paquete* paquete_aux = crear_paquete(FETCH_INSTRUCCION);
            paquete_aux->buffer= crear_buffer(sizeof(char)*string_length(instruccion)+1);
            aniadir_paquete_string(paquete_aux, instruccion);

            enviar_paquete(paquete_aux, socket_cliente);

            free(instruccion);
            void liberar_paquete(t_paquete* paquete);
        }
        default:
            log_warning(logger, "Modulo desconocido");
            break;
    }

    liberar_paquete(paquete);
}
