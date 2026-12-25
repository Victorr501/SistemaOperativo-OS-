# Guía del proyecto

## Contexto

Este repositorio contiene un sistema operativo educativo desarrollado desde cero para x86. El arranque está escrito en ensamblador NASM y el kernel en C. La BIOS inicia el código en modo real de 16 bits; el kernel se ejecuta en modo protegido de 32 bits.

El entorno de desarrollo habitual es Windows con WSL y Ubuntu. Desde WSL, la ruta del proyecto es:

```bash
cd '/mnt/d/Usuarios/victor/Proyectos/Programacion/SistemaOperativo(OS)'
```

## Archivos importantes

- `src/boot/boot.asm`: sector de arranque, carga del kernel y cambio a modo protegido.
- `src/boot/kernel_entry.asm`: puente de ensamblador a `kernel_main`.
- `src/kernel/kernel.c`: entrada del kernel en C.
- `src/kernel/vga/`: salida de texto y colores en pantalla VGA.
- `linker.ld`: disposición y dirección de enlace del kernel.
- `Makefile`: compilación, creación de la imagen y ejecución en QEMU.

## Compilación y ejecución

Ejecuta estos comandos desde la raíz del proyecto en WSL. Se necesitan NASM, GCC con soporte de 32 bits, `ld`, Make y QEMU.

```bash
make os-image.bin  # Compila la imagen sin iniciar QEMU.
make run           # Compila lo necesario e inicia QEMU.
make clean         # Elimina los binarios y objetos generados.
```

El objetivo predeterminado de `make` es `run`, por lo que también inicia QEMU. No uses `make clean` sin tener en cuenta que elimina los archivos generados existentes.

## Precauciones al trabajar

- El kernel se compila en entorno `freestanding`: no presupongas que dispone de la biblioteca estándar del sistema anfitrión.
- Mantén coherentes el código de arranque, el punto de entrada, el enlazador y la compilación. El bootloader se carga en `0x7C00`, el kernel en `0x10000`, la pila de 32 bits comienza en `0x90000` y el texto VGA usa `0xB8000`.
- El bootloader lee actualmente **dos sectores** para el kernel. Si cambia su tamaño o su carga, comprueba que la imagen contiene todo el código necesario y que las direcciones siguen siendo correctas.
- Respeta el estilo existente y explica los cambios de bajo nivel con claridad. Verifica los cambios con las herramientas disponibles e indica qué no se haya podido probar.
- Usa el código y el `Makefile` como referencia para el estado actual; no presentes objetivos o funcionalidades no implementadas como si ya existieran.


## Estructura del proyecto

```text
SistemaOperativo(OS)/
├── .claude/                   # Configuración, agentes, hooks y skills de Claude
├── .opencode/                 # Configuración de agentes OpenCode
├── src/
│   ├── boot/                  # Capa 0: Bootloader 16->32 bits (GDT, A20) y salto a C
│   │   ├── boot.asm
│   │   └── kernel_entry.asm
│   ├── kernel/                # Núcleo monolítico estructurado por capas (Anillo 0)
│   │   ├── arch/              # Capa 1: CPU, interrupciones (IDT, ISR, IRQ) y puertos E/S
│   │   ├── drivers/           # Capa 2: Controladores de hardware
│   │   │   ├── disk/          #   Controlador de disco (ATA/IDE)
│   │   │   ├── keyboard/      #   Controlador de teclado (PS/2)
│   │   │   └── vga/           #   Controlador de pantalla VGA (vga.c, vga.h)
│   │   ├── mm/                # Capa 3: Gestión de memoria (Paginación, kmalloc)
│   │   ├── fs/                # Capa 4: Sistema de archivos (VFS, RAMFS, persistencia)
│   │   ├── net/               # Capa 4: Pila de red (Ethernet, IP, DHCP, TCP/HTTP)
│   │   ├── syscall/           # Capa 5: Interfaz de llamadas al sistema (Syscalls)
│   │   └── kernel.c           # Punto de entrada en C y coordinador de inicialización
│   └── user/                  # Capa 6: Espacio de usuario y shell (Anillo 3)
├── .gitignore
├── CLAUDE.md
├── CONTRIBUTING.md
├── LICENSE
├── Makefile
├── README.md
└── linker.ld
```