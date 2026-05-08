#ifndef CICLO_H
#define CICLO_H

#include <utils/mensajes.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

t_log* logger;

typedef struct {
    uint32_t PC;
    uint8_t  AX;
    uint8_t  BX;
    uint8_t  CX;
    uint8_t  DX;
    uint32_t EAX;
    uint32_t EBX;
    uint32_t ECX;
    uint32_t EDX;
    uint32_t SI;
    uint32_t DI;
} t_registros_cpu;

t_registros_cpu contexto(int, uint32_t);
char* fetch(int, uint32_t, uint32_t);

#endif