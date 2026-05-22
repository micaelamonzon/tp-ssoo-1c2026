#include "main.h"
// Cliente

int main(int argc, char* argv[]) {
    // ./bin/io [Archivo Config] [Tipo]
    if (argc < 3) {
        switch (argc)
        {
        case 2:
            fprintf(stderr, "No se indicó el tipo de IO\n");
            break;
        
        case 1:
            fprintf(stderr, "No se indicó el archivo de Configuración.\n");
            break;
        }
        return EXIT_FAILURE;
    }

    // Leemos el tipo desde el argumento argv[2] (sleep, stdin, stdout)
    if(strcmp(argv[2], "SLEEP") == 0)       
        tipo_io = IO_SLEEP;
    else if(strcmp(argv[2], "STDIN") == 0)  
        tipo_io = IO_STDIN;
    else if(strcmp(argv[2], "STDOUT") == 0) 
        tipo_io = IO_STDOUT;
    else {
        fprintf(stderr, "Tipo de IO invalido: %s\n", argv[2]);
        return EXIT_FAILURE;
    }
    
    obtenerConfig(argv[1]);
    
    char nombre_log[32];
    sprintf(nombre_log, "io_%s.log", argv[2]); // "io_SLEEP.log", "io_STDIN.log", etc.
    logger = log_create(nombre_log, argv[2], true, log_level);

    // Conectarse al Scheduler y presentarse
    socket_scheduler = crear_conexion(ip_kernel_scheduler, puerto_kernel_scheduler);
    if(socket_scheduler == -1) {
        log_error(logger, "No se pudo conectar al Kernel Scheduler");
        return EXIT_FAILURE;
    }

    handshake_scheduler();

    log_info(logger, "## Conectado a Kernel Scheduler");

    // se queda esperando trabajo del Scheduler
    atender_scheduler();

    return 0;
}

void obtenerConfig(char* path) {
    config = config_create(path);
    ip_kernel_scheduler = config_get_string_value(config,"IP_KERNEL_SCHEDULER");
    puerto_kernel_scheduler = config_get_string_value(config, "PUERTO_KERNEL_SCHEDULER");
    log_level = log_level_from_string(config_get_string_value(config,"LOG_LEVEL"));
}

void handshake_scheduler() {
    // Le mandamos al Scheduler:
    // codigo = IO_HANDSHAKE
    // contenido = el tipo de IO (SLEEP, STDIN o STDOUT)
    t_paquete* paquete = crear_paquete(IO_HANDSHAKE);
    paquete->buffer = crear_buffer(sizeof(t_tipo_io));
    anadir_a_buffer(paquete->buffer, &tipo_io, sizeof(t_tipo_io));
    enviar_paquete(paquete, socket_scheduler);
    liberar_paquete(paquete);
}

void atender_scheduler() {
    // Loop infinito: el IO vive esperando trabajo
    while(1) {
        t_paquete* paquete = recibir_paquete(socket_scheduler);

        if(paquete == NULL) {
            log_error(logger, "Se perdio la conexion con el Scheduler");
            break;
        }

        switch(paquete->codigo_operacion) {
            case IO_EJECUTAR:
                // Segun el tipo de IO que somos, ejecutamos distinto
                if(tipo_io == IO_SLEEP)       ejecutar_sleep(paquete);
                else if(tipo_io == IO_STDIN)  ejecutar_stdin(paquete);
                else if(tipo_io == IO_STDOUT) ejecutar_stdout(paquete);
                break;
            default:
                log_error(logger, "Codigo de operacion desconocido");
                break;
        }

        liberar_paquete(paquete);
    }
}

void ejecutar_sleep(t_paquete* paquete) {
    uint32_t pid;
    uint32_t tiempo_ms;
    leer_buffer(paquete->buffer, &pid, sizeof(uint32_t));
    leer_buffer(paquete->buffer, &tiempo_ms, sizeof(uint32_t));

    log_info(logger, "## PID: %d - Inicio de IO", pid);
    log_info(logger, "## PID: %d - Haciendo sleep por %d milisegundos.", pid, tiempo_ms);

    // usleep espera microsegundos, por consigna es en milisegundos
    usleep(tiempo_ms * 1000);

    log_info(logger, "## PID: %d - Fin de IO", pid);

    // Avisamos al Scheduler que terminamos
    t_paquete* respuesta = crear_paquete(IO_FINALIZADA);
    respuesta->buffer = crear_buffer(sizeof(uint32_t));
    anadir_a_buffer(respuesta->buffer, &pid, sizeof(uint32_t));
    enviar_paquete(respuesta, socket_scheduler);
    liberar_paquete(respuesta);
}

void ejecutar_stdout(t_paquete* paquete) {
    // El Scheduler nos manda: PID + tamaño + contenido a imprimir
    uint32_t pid;
    uint32_t tamanio;
    leer_buffer(paquete->buffer, &pid,     sizeof(uint32_t));
    leer_buffer(paquete->buffer, &tamanio, sizeof(uint32_t));

    // Leemos el contenido
    char* contenido = malloc(tamanio + 1);
    leer_buffer(paquete->buffer, contenido, tamanio);
    contenido[tamanio] = '\0'; // aseguramos que termine en null

    // Logs obligatorios
    log_info(logger, "## PID: %d - Inicio de IO", pid);
    log_info(logger, "## PID: %d - %s", pid, contenido);
    log_info(logger, "## PID: %d - Fin de IO", pid);

    free(contenido);

    // Avisamos al Scheduler que terminamos
    t_paquete* respuesta = crear_paquete(IO_FINALIZADA);
    respuesta->buffer = crear_buffer(sizeof(uint32_t));
    anadir_a_buffer(respuesta->buffer, &pid, sizeof(uint32_t));
    enviar_paquete(respuesta, socket_scheduler);
    liberar_paquete(respuesta);
}

void ejecutar_stdin(t_paquete* paquete) {
    // El Scheduler nos manda: PID + cantidad de caracteres a leer
    uint32_t pid;
    uint32_t tamanio;
    leer_buffer(paquete->buffer, &pid,     sizeof(uint32_t));
    leer_buffer(paquete->buffer, &tamanio, sizeof(uint32_t));

    log_info(logger, "## PID: %d - Inicio de IO", pid); // LOG OBLIGATORIO
    log_info(logger, "## PID: %d - Ingrese %d caracteres:", pid, tamanio);

    // Leemos del teclado
    char* entrada = malloc(tamanio + 1);
    fgets(entrada, tamanio + 2, stdin); // +2 para el \n y el \0
    uint32_t leido = strlen(entrada);

    // sacar el \n si está
    if(leido > 0 && entrada[leido - 1] == '\n') {
        entrada[leido - 1] = '\0';
        leido--;
    }

    // completar con \0 si es más corto que lo pedido
    if(leido < tamanio) {
        memset(entrada + leido, '\0', tamanio - leido);
    }
    // Si ingresó más, fgets ya lo corta solo

    log_info(logger, "## PID: %d - Fin de IO", pid);

    // Devolvemos al Scheduler: PID + contenido leido
    t_paquete* respuesta = crear_paquete(IO_FINALIZADA);
    respuesta->buffer = crear_buffer(sizeof(uint32_t) + tamanio);
    anadir_a_buffer(respuesta->buffer, &pid,    sizeof(uint32_t));
    anadir_a_buffer(respuesta->buffer, entrada, tamanio);
    enviar_paquete(respuesta, socket_scheduler);

    free(entrada);
    liberar_paquete(respuesta);
}

/*
void finalizar_io(uint32_t pid) {
    log_info(logger, "## PID: %d - Fin de IO", pid);
    t_paquete* respuesta = crear_paquete(IO_FINALIZADA);
    respuesta->buffer = crear_buffer(sizeof(uint32_t));
    anadir_a_buffer(respuesta->buffer, &pid, sizeof(uint32_t));
    enviar_paquete(respuesta, socket_scheduler);
    liberar_paquete(respuesta);
}
*/