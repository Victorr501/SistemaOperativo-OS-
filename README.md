# 0S — Sistema Operativo Propio desde Cero

> Un sistema operativo minimalista, refinado y construido desde cero en **Ensamblador** y **C**, diseñado con una terminal siempre accesible y pensado para la integración nativa con inteligencia artificial.

---

## 1. Visión General e Identidad

Este proyecto nace como un entorno de aprendizaje profundo sobre arquitectura de computadores y desarrollo de bajo nivel (*OSDev*), con el objetivo de construir un sistema operativo funcional sin depender de ningún núcleo existente.

* **Filosofía Minimalista:** Código limpio, directo al hardware y sin capas innecesarias.
* **Identidad Visual:** Representada por un logotipo binario donde el **`0`** está compuesto por ceros y la **`S`** por unos, reflejando la transición directa desde el nivel de máquina hasta el software de sistema.
* **Interfaz y Terminal Persistente:** En su futura fase gráfica, el sistema mantendrá siempre una terminal desplegada y accesible como herramienta principal de control.
* **Integración Nativa con IA:** Arquitectura concebida a largo plazo para integrar capacidades de inteligencia artificial directamente como servicios del sistema.

---

## 2. Arquitectura y Stack Tecnológico

El sistema se divide en dos capas fundamentales que operan directamente sobre el hardware (*bare-metal* / entorno *freestanding*):

1. **Capa de Arranque — Ensamblador (NASM, Sintaxis Intel):**
   * Ejecución inicial desde el sector de arranque (`0x7C00`) en Modo Real (16 bits).
   * Carga de sectores adicionales, activación de la línea A20 y configuración de la **GDT** (*Global Descriptor Table*).
   * Transición a Modo Protegido (32 bits) / Modo Largo (64 bits), inicialización de la pila (`ESP`) y salto hacia el núcleo en C.

2. **Núcleo / Kernel — C (`src/kernel/`):**
   * Desarrollo en entorno *freestanding* (sin librería estándar del sistema anfitrión).
   * Control directo del hardware mediante punteros a direcciones físicas (MMIO, como el buffer de texto VGA en `0xB8000`) y puertos de Entrada/Salida (`0x60` para teclado).
   * Gestión de interrupciones (**IDT**), administración de memoria física/virtual y planificación de procesos.

---

## 3. Estructura del Repositorio

```text
SistemaOperativo(OS)/
├── .claude/                   # Configuración, agentes, hooks y skills de Claude
├── .opencode/                 # Configuración de agentes OpenCode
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

---

## 4. Roadmap del Proyecto

* [x] Configuración de entorno
* [ ] Aprender C y Ensamblador
* [x] Entender cómo funciona un sistema operativo
* [x] Crear arranque del sistema operativo

---

## 5. Objetivos y versiones

* [ ] Version 1.0
   * [x] Salto a C (32 bits) + escribir en pantalla con colores
      * [x] QEMU arranque sin reinicios en bucle (Triple Fault)
      * [x] Se limpie la pantalla de los mensajes de SeaBIOS
      * [x] Aparezca en la esquina superior izquierda el texto impreso desde C en 0xB8000 (y con el color que tú elijas), demostrando que ya estás en 32 bits y ejecutando tu kernel
   * [x] Gestión de archivos
      * [x] **Árbol jerárquico:** Directorio raíz (`/`) creado al inicio (`fs_init()`) mediante estructura hijo-hermano (*First-Child / Next-Sibling*) con puntero al padre (`parent`) y control de nombres duplicados.
      * [x] **Almacenamiento seguro en `.bss`:** *Pool* estático privado (`FsNode node_pool[64]`) con control de límites (`64` nodos máx., `32` bytes por nombre, `256` bytes por archivo) y retorno seguro de errores sin desbordamientos de memoria.
      * [x] **Operaciones CRUD (`fs.h`):**
         * [x] **Creación y escritura:** `fs_mkdir()`, `fs_touch()`, `fs_write()`
         * [x] **Lectura y navegación:** `fs_read()`, `fs_cd()` (soporta subcarpetas, `..` y `/`), `fs_ls()`, `fs_tree()`
         * [x] **Eliminación:** `fs_rm()` (libera el nodo en el *pool*; solo borra directorios vacíos)
   * [x] Control del teclado + Shell en RAM + Buffering circular (*Ring Buffer*)
      * [x] **Interrupciones de hardware (`arch/`):** puertos de E/S (`inb`, `outb`, `io_wait`), IDT de 256 entradas, manejadores base en `isr.asm` y PIC remapeado a los vectores 32–47. Una excepción muestra un aviso en lugar de reiniciar el equipo
      * [x] **Teclado PS/2:** lectura por IRQ1, distribución española en ASCII, Shift, Bloq Mayús y AltGr
      * [x] **Búfer circular en RAM:** 256 posiciones con `head` y `tail`; si se llena, descarta la tecla nueva
      * [x] **VGA:** retroceso (`\b`) y cursor de hardware
      * [x] **Shell (`src/user/shell/`):** lectura de línea con eco, separación de argumentos y utilidades de cadenas
         * [x] **Navegación y consulta:** `help`, `clear`, `ls`, `cd`, `pwd`, `tree`
         * [x] **Manipulación de archivos:** `mkdir`, `touch`, `write`, `cat`, `rm`
   * [x] Paginación + kmalloc + Disco duro real (archivos persistentes)
      * [x] **GDT ampliada + TSS (`arch/`):** segmentos de anillo 3 (`0x18`, `0x20`), TSS (`0x28`) y una segunda TSS (`0x30`) para que un doble fallo tenga pila propia. `#PF` y `#DF` muestran `CR2` y detienen el sistema
      * [x] **Memoria (`mm/`):** mapa E820, marcos de 4 KB (`pmm`), paginación con página de guarda bajo la pila y `kmalloc` / `kfree` con alineación
      * [x] **Drivers:** temporizador PIT (`timer/`), bus PCI (`pci/`) y disco ATA con LBA de 28 bits, IRQ14 y DMA (`disk/`)
      * [x] **Archivos persistentes (`fs/`):** superbloque, tabla de inodos y bloques de datos en `disk.img`, con las mismas funciones de `fs.h`
      * [x] **Shell:** comandos `sync` y `format`
      * [x] **Cimientos de multiprogramación (`proc/`):** PCB, `switch_context()`, cambio cooperativo entre tareas y entrada en anillo 3
   * [ ] Driver de red + DHCP + ping a internet
   * [ ] DNS + TCP/HTTP básico + Sistema completo integrado