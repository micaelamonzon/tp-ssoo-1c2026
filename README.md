# Plug & Pray (Ping-inux) 🖥️
 
> *"Because Hot-Plugging is an Act of Faith"* — *"Donde el Scheduler propone y el Segfault dispone"*
 
Trabajo Práctico Cuatrimestral de la cátedra **Sistemas Operativos** (UTN FRBA, 1C2026). Simulación de un sistema operativo distribuido escrita en **C**, donde cada módulo corre como un proceso real e independiente y se comunica con los demás por sockets, pudiendo desplegarse en distintas máquinas.
 
## Qué hace
 
El sistema planifica y ejecuta **Procesos simulados** sobre una arquitectura distribuida compuesta por:
 
- **Kernel Scheduler**: planifica los procesos con un modelo de 7 estados (NEW, READY, EXEC, BLOCK, EXIT, SUSP. READY, SUSP. BLOCK). Implementa planificación de largo, mediano y corto plazo, con tres algoritmos de corto plazo configurables por archivo de config: FIFO, Round Robin y Colas Multinivel no retroalimentadas (con desalojo entre colas opcional). Gestiona además semáforos Mutex con herencia de prioridades y coordina el desalojo por compactación de memoria.
- **Kernel Memory**: administra la memoria de instrucciones/contextos de ejecución y la memoria de usuario bajo el esquema de **segmentación pura**, con algoritmos de selección de hueco (Best Fit / Worst Fit) y compactación de memoria. Coordina la suspensión/des-suspensión de procesos moviendo sus segmentos entre los Memory Sticks y el SWAP.
- **CPU** (múltiples instancias): implementa un ciclo de instrucción simplificado (Fetch → Decode → Execute → Check Interrupt), con su propio set de registros (PC, AX/BX/CX/DX, EAX/EBX/ECX/EDX, SI/DI) y una MMU que traduce direcciones lógicas a físicas.
- **Memory Stick** (múltiples instancias): simula los chips de memoria física, atendiendo lecturas y escrituras.
- **IO** (STDIN, STDOUT, SLEEP): simula las operaciones de entrada/salida del sistema.
- **SWAP**: persiste en disco los segmentos de los procesos suspendidos, dividido en bloques de tamaño configurable.
Fue responsabilidad propia el desarrollo de los módulos **Kernel Scheduler** e **IO**; el módulo **Kernel Memory** estuvo a cargo de una compañera de equipo (Lara), con integración conjunta del resto.
 
## Características técnicas destacadas
 
- Comunicación entre módulos por **sockets**, con servidores multihilo para atender conexiones concurrentes de CPUs y módulos de IO.
- Set de instrucciones propio (scripting) con instrucciones aritméticas, de control de flujo, de acceso a memoria (`MOV_IN`, `MOV_OUT`, `COPY_MEM`) y syscalls (`MUTEX_CREATE/LOCK/UNLOCK`, `MEM_ALLOC/FREE`, `SLEEP`, `STDIN/STDOUT`, `INIT_PROC`, `EXIT`).
- Manejo de errores como Segmentation Fault (acceso fuera de segmento) y Blue Screen of Death (corrupción de memoria por desconexión de un Memory Stick).
- Logs estandarizados con la biblioteca `so-commons-library` provista por la cátedra.
- Archivos de configuración independientes por módulo (sin necesidad de recompilar entre pruebas).
- Deploy distribuido en múltiples máquinas, con scripts propios para automatizar el despliegue (`so-deploy`).
## Debugging y desafíos
 
Durante el desarrollo se trabajó fuerte en la detección y resolución de **race conditions**, **use-after-free**, **deadlocks** y errores de memoria detectados con **Valgrind**, además de la coordinación del protocolo de comunicación entre los distintos módulos.
 
## Stack
 
C, sockets POSIX, pthreads, `so-commons-library`, Makefiles.
