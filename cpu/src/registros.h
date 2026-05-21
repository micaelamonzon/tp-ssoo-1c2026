#ifndef REGISTROS_H
#define REGISTROS_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define CANT_REGISTROS 11

typedef struct {
    uint32_t PC;
    uint8_t AX, BX, CX, DX;
    uint32_t EAX, EBX, ECX, EDX, SI, DI;
} t_registros_cpu;

typedef struct {
    const char* nombre;
    void* direccion;
    size_t tamanio;
} t_registro;

void registros_inicializar(t_registro*, t_registros_cpu*);
t_registro* registros_buscar(t_registro*, const char*);
uint32_t registros_leer(t_registro*, const char*);
void registros_escribir(t_registro*, const char*, uint32_t);

#endif