# Desarrollo

Registro de lo implementado en cada versión y de las soluciones que hicieron falta por el camino. Se actualiza al terminar cada implementación, con la versión más reciente arriba.

## v0.4 — Gestión de archivos

### Qué se ha implementado

- Sistema de archivos jerárquico en RAM (`src/kernel/fs/`): crear, leer, escribir, borrar, navegar y mostrar el árbol.
- Demostración provisional al arrancar (`src/kernel/kernel.c`), hasta que haya teclado y shell.

### Soluciones surgidas durante el desarrollo

#### Carga dinámica del kernel mediante LBA

**Archivos:** `src/boot/boot.asm`, `Makefile`, `linker.ld`

- **Problema:** el bootloader leía siempre dos sectores (1024 bytes) y el kernel ya ocupaba 968. Al crecer, solo se habría cargado una parte, sin ningún error al compilar.
- **Solución:** el `Makefile` calcula cuántos sectores ocupa `kernel.bin` y `boot.asm` los lee todos mediante LBA, en bloques de hasta 32 KiB. Si la lectura falla, muestra un error y se detiene.
- **Límites:** el kernel, con su `.bss`, puede ocupar hasta 448 KiB; si los supera, falla el enlazado. Hace falta una BIOS compatible con LBA y arrancar desde disco duro o USB.

#### Inicialización a cero de la sección `.bss`

**Archivos:** `src/boot/kernel_entry.asm`, `linker.ld`

- **Problema:** `kernel.bin` no incluye `.bss`, donde van las variables globales y estáticas sin valor inicial. Esa memoria podía contener basura y mostrar como ocupados nodos libres del sistema de archivos.
- **Solución:** `kernel_entry.asm` pone a cero el rango entre `__bss_start` y `__bss_end` antes de llamar a `kernel_main`. Sirve para todos los módulos.
- **Límites:** solo limpia `.bss`; las variables locales hay que inicializarlas siempre.
