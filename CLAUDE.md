# Guía del proyecto

## Contexto

Este repositorio contiene un sistema operativo educativo desarrollado desde cero para x86, orientado a computadoras personales. El arranque está escrito en ensamblador NASM y el kernel en C. La BIOS inicia el código en modo real de 16 bits; el kernel se ejecuta en modo protegido de 32 bits.

El entorno de desarrollo habitual es Windows con WSL y Ubuntu. Desde WSL, la ruta del proyecto es:

```bash
cd '/mnt/d/Usuarios/victor/Proyectos/Programacion/SistemaOperativo(OS)'
```

## Archivos importantes

- `src/boot/boot.asm`: sector de arranque, carga del kernel y cambio a modo protegido.
- `src/boot/kernel_entry.asm`: puente de ensamblador a `kernel_main`.
- `src/kernel/kernel.c`: entrada del kernel en C y coordinador de inicialización.
- `src/kernel/arch/`: puertos de E/S (`io.c`), GDT (`gdt.c`, `gdt_flush.asm`), TSS y tarea del doble fallo (`tss.c`), IDT, PIC y registro de manejadores (`interrupts.c`), y manejadores base (`isr.asm`).
- `src/kernel/drivers/vga/`: salida de texto, colores y cursor en pantalla VGA (`vga.c`, `vga.h`).
- `src/kernel/drivers/keyboard/`: teclado PS/2 con distribución española y búfer circular (`keyboard.c`, `keyboard.h`).
- `src/kernel/drivers/timer/`: temporizador PIT a 100 Hz (`timer.c`, `timer.h`).
- `src/kernel/drivers/pci/`: búsqueda y configuración de dispositivos PCI (`pci.c`, `pci.h`).
- `src/kernel/drivers/disk/`: disco ATA del esclavo primario, con DMA o PIO (`ata.c`, `ata.h`).
- `src/kernel/mm/`: marcos físicos (`pmm.c`), paginación (`paging.c`) y heap del kernel (`kheap.c`).
- `src/kernel/proc/`: tareas del kernel con cambio cooperativo (`proc.c`, `switch.asm`).
- `src/kernel/lib/`: utilidades de cadenas y memoria sin dependencias de hardware (`string.c`, `string.h`).
- `src/kernel/fs/`: sistema de archivos persistente. `fs.h` es la interfaz pública, `fs.c` gestiona nombres y carpetas, y `diskfs.c`, el formato en disco.
- `src/user/shell/`: intérprete de comandos (`shell.c`, `shell.h`). Por ahora se enlaza en `kernel.bin`, se ejecuta en anillo 0 y llama directamente a `fs`, porque aún no hay syscalls.
- `linker.ld`: disposición y dirección de enlace del kernel.
- `Makefile`: compilación recursiva, creación de la imagen y ejecución en QEMU.

## Compilación y ejecución

Ejecuta estos comandos desde la raíz del proyecto en WSL. Se necesitan NASM, GCC con soporte de 32 bits, `ld`, Make y QEMU.

```bash
make os-image.bin  # Compila la imagen sin iniciar QEMU.
make run           # Compila lo necesario e inicia QEMU.
make clean         # Elimina los binarios y objetos generados. Conserva disk.img.
```

`make run` crea `disk.img` (16 MiB) si no existe. Contiene los archivos del usuario del sistema operativo: no lo borres ni lo recrees sin permiso.

El objetivo predeterminado de `make` es `run`, por lo que también inicia QEMU. No uses `make clean` sin tener en cuenta que elimina los archivos generados existentes.

## Arquitectura y reglas de capas

El sistema sigue una **arquitectura monolítica modular estructurada por capas** (Anillo 0 en un único binario `kernel.bin`, con separación lógica estricta por carpetas):

- **Flujo descendente obligatorio:** Las capas superiores solo pueden invocar funciones públicas de capas inferiores, nunca al revés (por ejemplo: `user` -> `syscall` -> `fs`/`net` -> `mm` / `drivers` -> `arch`).
- **Encapsulamiento por recurso:** Cada carpeta es dueña exclusiva de su dominio de hardware o gestión. Ningún módulo externo debe manipular recursos que no le corresponden:
  - Solo `drivers/vga/` escribe en la memoria de video `0xB8000`.
  - Solo `drivers/disk/` o `drivers/keyboard/` acceden a sus puertos de E/S correspondientes.
  - Solo `mm/` administra la memoria física, la paginación y las reservas dinámicas (`kmalloc`). Cualquier módulo (como `net/` o `fs/`) debe solicitar memoria mediante las funciones públicas de `mm/`.
- **Comunicación mediante contratos (`.h`):** La interacción entre módulos se realiza únicamente a través de las funciones declaradas en sus archivos de cabecera (`.h`). Las funciones y variables internas de cada archivo `.c` deben mantenerse privadas con `static`.
- **Coordinación centralizada:** `kernel_main()` actúa como punto de inicialización ordenado de las distintas capas del núcleo.

## Planes por versión

Todo plan de trabajo se guarda en `dev/vX.Y/implementacion.md`, en la carpeta de su versión (por ejemplo, `dev/v0.4/implementacion.md`). Usa la skill `planificar-version`, que contiene la plantilla y la lista de revisión.

- **Al pedir un plan:** identifica la versión por lo que diga el usuario o por la rama actual; si no está clara, pregunta. Crea o actualiza el archivo sin perder lo ya completado. Si la herramienta obliga a escribir el plan en otra ubicación, cópialo a `dev/` en cuanto sea posible.
- **Antes de presentarlo:** revisa que cubra todos los objetivos de la versión en `README.md`, respete las capas e incluya pasos y pruebas. No escribas código hasta que el usuario lo apruebe.
- **Durante la implementación:** marca los pasos completados y refleja en el plan los cambios de diseño.
- **Al terminar:** contrasta el plan con el código, marca solo lo comprobado y anota lo pendiente.

## Registro de desarrollo

`desarrollo.md`, en la raíz, recoge lo implementado en cada versión. Actualízalo **cada vez que termines una implementación**, después de verificarla y sin esperar a que el usuario lo pida:

- Añade la información en el apartado de su versión (`## vX.Y — Título`), con la versión más reciente arriba. Si el apartado ya existe, complétalo sin borrar lo anterior.
- Resume qué se ha implementado y en qué archivos.
- Explica las soluciones no previstas que hayan surgido, cada una con un nombre claro y sus puntos **Problema**, **Solución** y **Límites**.
- Registra solo lo implementado y comprobado. Los planes y las tareas pendientes van en `dev/vX.Y/implementacion.md`.

## Precauciones al trabajar

- El kernel se compila en entorno `freestanding`: no presupongas que dispone de la biblioteca estándar del sistema anfitrión.
- Mantén coherentes el código de arranque, el punto de entrada, el enlazador y la compilación. El bootloader se carga en `0x7C00`, el kernel en `0x10000`, la pila de 32 bits comienza en `0x90000` y el texto VGA usa `0xB8000`.
- El bootloader carga el kernel **completo mediante LBA**: el `Makefile` calcula `KERNEL_SECTORS` a partir de `kernel.bin`. El kernel y su `.bss` no pueden pasar de `0x80000`; `linker.ld` hace fallar el enlazado si lo superan. Si cambias la carga, comprueba que la imagen y las direcciones siguen siendo correctas.
- `kernel_entry.asm` pone a cero `.bss` antes de llamar a `kernel_main`. No elimines los símbolos `__bss_start` y `__bss_end` de `linker.ld`.
- `gdt_init()` sustituye la GDT de `boot.asm`. Los selectores de `gdt.h` están repetidos en `gdt_flush.asm`, `isr.asm` y `switch.asm`: cámbialos a la vez. `InterruptFrame` (`interrupts.h`) debe coincidir con el orden en que apila `isr.asm`.
- `boot.asm` deja el mapa de memoria E820 en `0x500`, y `pmm_init()` lo lee.
- La página `0x80000` no está mapeada: es la guarda de la pila del kernel (`0x81000`–`0x90000`). Direcciones virtuales: heap en `0xD0000000`, pilas de las tareas en `0xE0000000` y tablas de páginas en `0xFFC00000`.
- `kmalloc` devuelve direcciones virtuales. Para DMA, tradúcelas con `paging_virt_to_phys()`, página a página. No llames a `kmalloc` ni al disco desde una interrupción.
- El disco de arranque es el maestro primario y `disk.img`, el esclavo. `ata.c` solo debe seleccionar el esclavo.
- Si cambias `Inode` o `Superblock` (`diskfs`), aumenta `DISKFS_VERSION`: los discos existentes dejarían de ser compatibles.
- `arch/` no puede llamar a los drivers: cada driver registra su manejador con `interrupts_register()` y activa su IRQ con `irq_unmask()`.
- No des el mismo nombre a un `.c` y a un `.asm` de la misma carpeta: ambos generarían el mismo `.o`.
- Respeta el estilo existente y explica los cambios de bajo nivel con claridad. Verifica los cambios con las herramientas disponibles e indica qué no se haya podido probar.
- Usa el código y el `Makefile` como referencia para el estado actual; no presentes objetivos o funcionalidades no implementadas como si ya existieran.

## Estructura del proyecto

```text
SistemaOperativo(OS)/
├── .claude/                   # Configuración, agentes, hooks y skills de Claude
├── .opencode/                 # Configuración de agentes OpenCode
├── dev/                       # Planes de implementación por versión
│   └── vX.Y/
│       └── implementacion.md
├── src/
│   ├── boot/                  # Capa 0: Bootloader 16->32 bits (GDT, A20) y salto a C
│   │   ├── boot.asm
│   │   └── kernel_entry.asm
│   ├── kernel/                # Núcleo monolítico estructurado por capas (Anillo 0)
│   │   ├── arch/              # Capa 1: CPU, GDT, TSS, interrupciones (IDT, ISR, IRQ) y puertos E/S
│   │   ├── drivers/           # Capa 2: Controladores de hardware
│   │   │   ├── disk/          #   Controlador de disco (ATA/IDE, PIO y DMA)
│   │   │   ├── keyboard/      #   Controlador de teclado (PS/2)
│   │   │   ├── pci/           #   Bus PCI: búsqueda y configuración de dispositivos
│   │   │   ├── timer/         #   Temporizador PIT (IRQ0)
│   │   │   └── vga/           #   Controlador de pantalla VGA (vga.c, vga.h)
│   │   ├── lib/               # Utilidades sin hardware (cadenas), para cualquier capa
│   │   ├── mm/                # Capa 3: Gestión de memoria (PMM, paginación, kmalloc)
│   │   ├── fs/                # Capa 4: Sistema de archivos persistente
│   │   ├── net/               # Capa 4: Pila de red (Ethernet, IP, DHCP, TCP/HTTP)
│   │   ├── proc/              # Capa 4: Tareas (PCB y cambio de contexto)
│   │   ├── syscall/           # Capa 5: Interfaz de llamadas al sistema (Syscalls)
│   │   └── kernel.c           # Punto de entrada en C y coordinador de inicialización
│   └── user/                  # Capa 6: Espacio de usuario y shell (Anillo 3)
├── .gitignore
├── CLAUDE.md
├── CONTRIBUTING.md
├── LICENSE
├── Makefile
├── README.md
├── desarrollo.md              # Registro de lo implementado en cada versión
└── linker.ld
```