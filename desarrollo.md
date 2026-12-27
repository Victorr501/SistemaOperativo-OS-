# Desarrollo

Registro de lo implementado en cada versión y de las soluciones que hicieron falta por el camino. Se actualiza al terminar cada implementación, con la versión más reciente arriba.

## v0.6 — Paginación + kmalloc + Disco persistente + Cimientos de multiprogramación

### Qué se ha implementado

- Segmentos y TSS (`src/kernel/arch/`): GDT propia del kernel con segmentos de anillo 3, TSS principal y una segunda TSS para el doble fallo. Los fallos de página y los dobles fallos muestran también `CR2`.
- Memoria (`src/kernel/mm/`): marcos de 4 KiB según el mapa E820 que obtiene `boot.asm`, paginación con identity mapping de 4 MiB, y `kmalloc`, `kmalloc_aligned` y `kfree`.
- Temporizador PIT a 100 Hz (`src/kernel/drivers/timer/`) y acceso al bus PCI (`src/kernel/drivers/pci/`).
- Disco ATA (`src/kernel/drivers/disk/`): lectura y escritura con DMA e IRQ14, o con PIO si no hay DMA, siempre con un límite de tiempo.
- Archivos persistentes (`src/kernel/fs/`): `diskfs.c` guarda superbloque, inodos y datos en `disk.img`. Las funciones de `fs.h` no cambian; se añaden `fs_sync()` y `fs_format()`, y desaparece el tipo `FsNode`. Admite 256 elementos y 4 KiB por archivo.
- Shell (`src/user/shell/`): comandos `sync` y `format`, este último con confirmación.
- Tareas (`src/kernel/proc/`): PCB, `switch_context()`, cambio cooperativo, bloqueo y paso a anillo 3. Todavía no las usa ningún programa.
- `Makefile`: crea `disk.img` si no existe y la conecta como segundo disco.

### Soluciones surgidas durante el desarrollo

#### Doble fallo con pila propia

**Archivos:** `src/kernel/arch/tss.c`, `src/kernel/arch/interrupts.c`, `src/kernel/mm/paging.c`

- **Problema:** `esp0` solo se usa al pasar del anillo 3 al 0. Si se desborda la pila del kernel, la CPU no puede apilar ni el fallo de página ni el doble fallo, y se reinicia.
- **Solución:** una página sin mapear bajo cada pila detecta el desbordamiento, y el vector 8 cambia a una tarea con su propia TSS y su propia pila.
- **Límites:** se muestra el error, pero no se puede continuar. Un salto en la pila mayor de 4 KiB podría pasar por encima de la página de guarda.

#### Edición de las tablas de páginas con la paginación activa

**Archivos:** `src/kernel/mm/paging.c`

- **Problema:** las tablas nuevas pueden estar en cualquier marco de la RAM, también fuera de los 4 MiB con identity mapping, donde el kernel no podría escribirlas.
- **Solución:** la última entrada del directorio apunta al propio directorio. Así, todas las tablas aparecen a partir de `0xFFC00000`.
- **Límites:** los últimos 4 MiB de direcciones virtuales quedan reservados.

#### Direcciones físicas para el DMA

**Archivos:** `src/kernel/drivers/disk/ata.c`, `src/kernel/mm/paging.c`

- **Problema:** el controlador accede a la RAM sin pasar por la MMU, y un búfer de `kmalloc` puede ocupar marcos que no son contiguos.
- **Solución:** cada entrada de la PRDT describe como máximo una página, con la dirección de `paging_virt_to_phys()`. Antes de transferir se comprueba que nada cruza un límite de 64 KiB.
- **Límites:** los datos pasan por un búfer intermedio de 16 KiB, es decir, 32 sectores por orden.

#### Escritura segura ante un corte

**Archivos:** `src/kernel/fs/diskfs.c`

- **Problema:** si el equipo se apaga mientras se sobrescribe un archivo, podría quedar mezclado el contenido antiguo con el nuevo.
- **Solución:** el contenido nuevo se escribe en bloques libres y solo después se cambia el inodo. El mapa de bloques ocupados no se guarda en disco: se reconstruye al arrancar, por lo que no puede quedar incoherente.
- **Límites:** sobrescribir un archivo necesita espacio libre para la versión nueva. Cada cambio vacía la caché del disco, más seguro pero más lento. Por eso `sync` no suele tener nada pendiente.

#### Protección de discos con otros datos

**Archivos:** `src/kernel/fs/fs.c`, `src/kernel/fs/diskfs.c`

- **Problema:** formatear siempre que falte el número mágico borraría un disco con otro contenido.
- **Solución:** solo se formatea automáticamente si el sector 0 está a cero. En otro caso, o si los inodos no son coherentes, se avisa y no se escribe nada hasta ejecutar `format`.
- **Límites:** un disco con el sector 0 a cero y datos en otros sectores se considera nuevo. No hay reparación de discos dañados.

## v0.5 — Control del teclado + Shell en RAM + Buffering circular

### Qué se ha implementado

- Interrupciones (`src/kernel/arch/`): puertos de E/S, IDT de 256 entradas, manejadores base en ensamblador y PIC remapeado a los vectores 32–47. Las excepciones de la CPU muestran vector, código de error y `EIP`, y detienen el sistema (`src/kernel/kernel.c`).
- Teclado PS/2 (`src/kernel/drivers/keyboard/`): distribución española, Shift, Bloq Mayús, AltGr y búfer circular de 256 posiciones.
- Pantalla (`src/kernel/drivers/vga/`): retroceso, cursor de hardware y color rojo para los errores.
- Utilidades de cadenas (`src/kernel/lib/`): `strlen`, `strcmp`, `strcpy` y `strtok`.
- Ruta de la carpeta actual (`src/kernel/fs/`): `fs_pwd()`.
- Shell (`src/user/shell/`): `help`, `clear`, `ls`, `cd`, `pwd`, `tree`, `mkdir`, `touch`, `write`, `cat` y `rm`. Sustituye a la demostración de v0.4.

### Soluciones surgidas durante el desarrollo

#### Registro de manejadores de interrupción

**Archivos:** `src/kernel/arch/interrupts.c`, `src/kernel/drivers/keyboard/keyboard.c`, `src/kernel/kernel.c`

- **Problema:** las interrupciones llegan a `arch/`, la capa más baja, que no puede llamar al teclado ni a la pantalla sin romper el flujo entre capas.
- **Solución:** `arch/` ofrece `interrupts_register()`. El teclado registra su función para la IRQ1 y `kernel.c`, la que muestra las excepciones.
- **Límites:** hay un solo manejador por vector, y solo para los vectores 0–47.

#### Espera del teclado sin perder teclas

**Archivos:** `src/kernel/drivers/keyboard/keyboard.c`, `src/kernel/arch/interrupts.c`

- **Problema:** si una tecla llega después de comprobar que el búfer está vacío y antes de ejecutar `hlt`, la CPU se duerme con la tecla sin leer hasta la siguiente pulsación.
- **Solución:** la comprobación se hace con las interrupciones deshabilitadas y se duerme con `sti` y `hlt` seguidos. La CPU no atiende interrupciones entre ambas instrucciones.
- **Límites:** `keyboard_getchar()` siempre deja las interrupciones habilitadas al volver.

#### Prefijo de las teclas extendidas

**Archivos:** `src/kernel/drivers/keyboard/keyboard.c`

- **Problema:** AltGr, necesaria en el teclado español para `@` o `#`, envía el prefijo `0xE0`. Otras teclas, como las flechas, pueden enviar `0xE0 0x2A`, que sin tener en cuenta el prefijo parece un Shift pulsado.
- **Solución:** tras `0xE0` solo se atiende AltGr y se ignora cualquier otro código.
- **Límites:** no funcionan las flechas ni el teclado numérico. `ñ`, las tildes y los demás caracteres que no son ASCII se ignoran.

#### Dependencias de las cabeceras

**Archivos:** `Makefile`

- **Problema:** al modificar un `.h` no se recompilaban los `.c` que lo incluyen, y podían mezclarse objetos incoherentes.
- **Solución:** GCC genera con `-MMD -MP` un archivo `.d` con las dependencias de cada objeto, y el `Makefile` los incluye.
- **Límites:** no cubre los `.asm`. Los objetos compilados antes de este cambio no tienen `.d`: conviene ejecutar `make clean` una vez.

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
