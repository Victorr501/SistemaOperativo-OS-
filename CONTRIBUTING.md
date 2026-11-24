# Guía de Contribución y Estándares de Desarrollo (`CONTRIBUTING.md`)

Este documento define las reglas técnicas, estándares de formato y convenciones de arquitectura para mantener limpio, seguro y mantenible el código del sistema operativo (escrito en **Ensamblador** y **C**).

---

## 1. Convenciones de Código

### 1.1 Estándares para C (`src/kernel/`)
* **Indentación y formato:**
  * Usar **4 espacios** por nivel de indentación (nunca tabulaciones reales).
  * Estilo de llaves **K&R** (llave de apertura en la misma línea de la declaración de función o estructura de control).
  * Límite recomendado de **80–100 caracteres** por línea.
* **Nomenclatura (`snake_case`):**
  * **Funciones y variables:** Minúsculas separadas por guiones bajos (`void init_vga(void);`, `uint32_t memory_size;`).
  * **Constantes y Macros:** Mayúsculas con guiones bajos (`#define VGA_ADDRESS 0xB8000`, `#define SCREEN_WIDTH 80`).
  * **Estructuras y tipos definidos:** Acabados en `_t` (`typedef struct { ... } gdt_entry_t;`).
* **Tipos de datos estrictos:**
  * Prohibido usar tipos ambiguos (`int`, `long`) al interactuar con hardware o estructuras de memoria.
  * Usar siempre tipos de ancho fijo de `<stdint.h>` (`uint8_t`, `uint16_t`, `uint32_t`, `uint64_t`).
* **Palabras clave obligatorias:**
  * `volatile`: Obligatoria en punteros que acceden a memoria mapeada de dispositivos (MMIO, como `0xB8000`) para evitar que el compilador optimice o elimine lecturas/escrituras críticas.
  * `static`: Obligatoria en funciones y variables globales internas de un archivo `.c` para evitar colisiones de símbolos.
* **Archivos de cabecera (`.h`):**
  * Todo archivo `.c` debe tener su cabecera `.h` correspondiente protegida con guardas de inclusión (`#ifndef`, `#define`, `#endif`).
* **Compilación estricta:**
  * Todo el código debe compilar sin advertencias bajo los flags `-Wall -Wextra -Werror`.

### 1.2 Estándares para Ensamblador (`src/boot/`)
* **Sintaxis y herramientas:**
  * Se utilizará exclusivamente **sintaxis Intel** ensamblada con **NASM** (`instrucción destino, origen`).
* **Nomenclatura y etiquetas:**
  * **Instrucciones y registros:** Siempre en minúsculas (`mov eax, 0x10`, `cli`, `hlt`).
  * **Etiquetas globales (exportadas hacia C):** En `snake_case` minúsculo (`load_gdt:`, `enable_a20:`).
  * **Etiquetas locales (saltos internos dentro de una rutina):** Prefijadas con un punto (`.loop:`, `.done:`).
  * **Constantes (`equ`):** En mayúsculas (`CODE_SEG equ 0x08`).
* **Documentación en línea:**
  * Cada bloque lógico debe incluir comentarios explicando su propósito y el estado esperado de los registros críticos (`EAX`, `ESP`, `CR0`, etc.).

---

## 2. Convenciones de Llamadas (ABI: Ensamblador ↔ C)
*(Sección pendiente: definir arquitectura base 32/64 bits, paso de parámetros por pila o registros, preservación de registros y limpieza del stack).*

---

## 3. Flujo de Trabajo en Git
*(Sección pendiente: estrategia de ramas, convención de mensajes de commit y reglas antes de fusionar cambios a `main`).*