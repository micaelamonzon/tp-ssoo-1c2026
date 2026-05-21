#include "registros.h"

static void crear_registro(t_registro* registro, const char* nombre, void* direccion, size_t tamanio) {
    registro->nombre = nombre;
    registro->direccion = direccion;
    registro->tamanio = tamanio;
}

void registros_inicializar(t_registro* registros, t_registros_cpu* cpu) {
    crear_registro(&registros[0], "PC", &cpu->PC, sizeof(uint32_t));
    crear_registro(&registros[1], "AX", &cpu->AX, sizeof(uint8_t));
    crear_registro(&registros[2], "BX", &cpu->BX, sizeof(uint8_t));
    crear_registro(&registros[3], "CX", &cpu->CX, sizeof(uint8_t));
    crear_registro(&registros[4], "DX", &cpu->DX, sizeof(uint8_t));
    crear_registro(&registros[5], "EAX", &cpu->EAX, sizeof(uint32_t));
    crear_registro(&registros[6], "EBX", &cpu->EBX, sizeof(uint32_t));
    crear_registro(&registros[7], "ECX", &cpu->ECX, sizeof(uint32_t));
    crear_registro(&registros[8], "EDX", &cpu->EDX, sizeof(uint32_t));
    crear_registro(&registros[9], "SI", &cpu->SI, sizeof(uint32_t));
    crear_registro(&registros[10], "DI", &cpu->DI, sizeof(uint32_t));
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