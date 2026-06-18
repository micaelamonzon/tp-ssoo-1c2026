#include "registros.h"

static void crear_registro(t_registro* registro, const char* nombre, void* direccion, size_t tamanio) {
    registro->nombre = nombre;
    registro->direccion = direccion;
    registro->tamanio = tamanio;
}

void registros_inicializar(t_registro* registros, t_registros_cpu* cpu) {
    crear_registro(&registros[0], "PC", &cpu->pc, sizeof(uint32_t));
    crear_registro(&registros[1], "AX", &cpu->ax, sizeof(uint8_t));
    crear_registro(&registros[2], "BX", &cpu->bx, sizeof(uint8_t));
    crear_registro(&registros[3], "CX", &cpu->cx, sizeof(uint8_t));
    crear_registro(&registros[4], "DX", &cpu->dx, sizeof(uint8_t));
    crear_registro(&registros[5], "EAX", &cpu->eax, sizeof(uint32_t));
    crear_registro(&registros[6], "EBX", &cpu->ebx, sizeof(uint32_t));
    crear_registro(&registros[7], "ECX", &cpu->ecx, sizeof(uint32_t));
    crear_registro(&registros[8], "EDX", &cpu->edx, sizeof(uint32_t));
    crear_registro(&registros[9], "SI", &cpu->si, sizeof(uint32_t));
    crear_registro(&registros[10], "DI", &cpu->di, sizeof(uint32_t));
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
    if(registro->tamanio == sizeof(uint8_t)) {
        return *(uint8_t*) registro->direccion;
    }
    return *(uint32_t*) registro->direccion;
}

void registros_escribir(t_registro* registros, const char* nombre, uint32_t valor) {
    t_registro* registro = registros_buscar(registros, nombre);
    if(registro == NULL) return;
    if(registro->tamanio == sizeof(uint8_t)) {
        *(uint8_t*) registro->direccion = (uint8_t) valor;
    }
    else {
        *(uint32_t*) registro->direccion = valor;
    }
}

size_t registros_obtener_tamano(t_registro* registros, const char* nombre) {
    t_registro* registro = registros_buscar(registros, nombre);
    if(registro == NULL) return sizeof(uint32_t);
    return registro->tamanio;
}