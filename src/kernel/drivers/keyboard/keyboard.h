// Teclado PS/2 con distribución española y búfer circular

#ifndef KEYBOARD_H
#define KEYBOARD_H

// Debe llamarse después de interrupts_init()
void keyboard_init(void);

// Devuelve 1 si hay alguna tecla pendiente de leer y 0 si no
int keyboard_has_char(void);

// Devuelve la tecla más antigua en ASCII. Si no hay ninguna, espera con la CPU dormida.
// Al volver, las interrupciones quedan habilitadas.
char keyboard_getchar(void);

#endif
