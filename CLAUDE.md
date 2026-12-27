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
- `src/kernel/arch/`: puertos de E/S (`io.c`), IDT, PIC y registro de manejadores (`interrupts.c`), y manejadores base (`isr.asm`).
- `src/kernel/drivers/vga/`: salida de texto, colores y cursor en pantalla VGA (`vga.c`, `vga.h`).
- `src/kernel/drivers/keyboard/`: teclado PS/2 con distribución española y búfer circular (`keyboard.c`, `keyboard.h`).
- `src/kernel/lib/`: utilidades de cadenas sin dependencias de hardware (`string.c`, `string.h`).
- `src/kernel/fs/`: sistema de archivos jerárquico en RAM (`fs.c`, `fs.h`).
- `src/user/shell/`: intérprete de comandos (`shell.c`, `shell.h`). Por ahora se enlaza en `kernel.bin`, se ejecuta en anillo 0 y llama directamente a `fs`, porque aún no hay syscalls.
- `linker.ld`: disposición y dirección de enlace del kernel.
- `Makefile`: compilación recursiva, creación de la imagen y ejecución en QEMU.

## Compilación y ejecución

Ejecuta estos comandos desde la raíz del proyecto en WSL. Se necesitan NASM, GCC con soporte de 32 bits, `ld`, Make y QEMU.

```bash
make os-image.bin  # Compila la imagen sin iniciar QEMU.
make run           # Compila lo necesario e inicia QEMU.
make clean         # Elimina los binarios y objetos generados.
```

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
- Las interrupciones usan la GDT que `boot.asm` deja en `0x7C00`: no sobrescribas esa zona. `InterruptFrame` (`interrupts.h`) debe coincidir con el orden en que apila `isr.asm`.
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
│   │   ├── arch/              # Capa 1: CPU, interrupciones (IDT, ISR, IRQ) y puertos E/S
│   │   ├── drivers/           # Capa 2: Controladores de hardware
│   │   │   ├── disk/          #   Controlador de disco (ATA/IDE)
│   │   │   ├── keyboard/      #   Controlador de teclado (PS/2)
│   │   │   └── vga/           #   Controlador de pantalla VGA (vga.c, vga.h)
│   │   ├── lib/               # Utilidades sin hardware (cadenas), para cualquier capa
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
├── desarrollo.md              # Registro de lo implementado en cada versión
└── linker.ld
```