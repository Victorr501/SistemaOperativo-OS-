// Utilidades de cadenas y memoria. No dependen del hardware: puede usarlas cualquier capa.

#ifndef STRING_H
#define STRING_H

#include <stddef.h>

size_t strlen(const char *str);

// Devuelve 0 si son iguales, negativo si a va antes que b y positivo si va después
int strcmp(const char *a, const char *b);

// dest debe tener sitio para src y su '\0'
char *strcpy(char *dest, const char *src);

void *memset(void *dest, int value, size_t count);

// Las dos zonas no pueden solaparse
void *memcpy(void *dest, const void *src, size_t count);

// Separa str en fragmentos, modificándola. La primera llamada recibe la cadena y las
// siguientes, NULL. Devuelve NULL cuando no quedan fragmentos. Con delimiters = ""
// devuelve todo lo que falte. Solo puede haber una separación en curso.
char *strtok(char *str, const char *delimiters);

#endif
