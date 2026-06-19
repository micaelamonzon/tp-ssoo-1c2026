#include "registros.h"

static void crear_registro(t_registro* registro, const char* nombre, void* direccion, size_t tamanio) {
    registro->nombre = nombre;
    registro->direccion = direccion;
    registro->tamanio = tamanio;
}

void registros_inicializar(t_registro* registros, t_registros_cpu* cpu) {
    int i = 0;
    crear_registro(&registros[i++], "PC", &cpu->pc, sizeof(uint32_t));
    crear_registro(&registros[i++], "AX", &cpu->ax, sizeof(uint8_t));
    crear_registro(&registros[i++], "BX", &cpu->bx, sizeof(uint8_t));
    crear_registro(&registros[i++], "CX", &cpu->cx, sizeof(uint8_t));
    crear_registro(&registros[i++], "DX", &cpu->dx, sizeof(uint8_t));
    crear_registro(&registros[i++], "EAX", &cpu->eax, sizeof(uint32_t));
    crear_registro(&registros[i++], "EBX", &cpu->ebx, sizeof(uint32_t));
    crear_registro(&registros[i++], "ECX", &cpu->ecx, sizeof(uint32_t));
    crear_registro(&registros[i++], "EDX", &cpu->edx, sizeof(uint32_t));
    crear_registro(&registros[i++], "SI", &cpu->si, sizeof(uint32_t));
    crear_registro(&registros[i++], "DI", &cpu->di, sizeof(uint32_t));
}

t_registro* registros_buscar(t_registro* registros, const char* nombre) {
    for(int i = 0; i < CANT_REGISTROS; i++) {
        if(strcmp(registros[i].nombre, nombre) == 0) {
            return &registros[i];
        }
    }
    return NULL;
}

uint32_t registros_leer(t_registro* registros, const char* nombre) {
    t_registro* registro = registros_buscar(registros, nombre);
    if(registro == NULL) return 0;
    uint32_t valor = 0; 
    memcpy(&valor, registro->direccion, registro->tamanio);
    return valor;
}

void registros_escribir(t_registro* registros, const char* nombre, uint32_t valor) {
    t_registro* registro = registros_buscar(registros, nombre);
    if(registro == NULL) return;
    memcpy(registro->direccion, &valor, registro->tamanio);
}

size_t registros_obtener_tamano(t_registro* registros, const char* nombre) {
    t_registro* registro = registros_buscar(registros, nombre);
    //Si no existe, devolvemos un tamaño por defecto
    if(registro == NULL) return sizeof(uint32_t);
    return registro->tamanio;
}