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
.
├── docs/
│   ├── IA/
│   │   └── constitution.md   # Directrices futuras para asistentes de IA
│   ├── BOOT_PROCESS.md       # Detalle técnico del proceso de arranque
│   ├── BULD_SYSTEM.md        # Explicación del Makefile y Linker Script
│   └── MEMORY_MAP.md         # Mapa de memoria física y zonas reservadas
├── src/
│   ├── boot/                 # Código fuente en Ensamblador (Bootloader)
│   └── kernel/               # Código fuente en C (Kernel y drivers)
├── .gitignore                # Exclusión de binarios, objetos e imágenes ISO/IMG
├── CONTRIBUTING.md           # Estándares de código (C/ASM), ABI y flujo Git
├── LICENSE                   # Licencia del proyecto
├── Makefile                  # Automatización de compilación y enlazado
└── README.md                 # Documentación principal del proyecto
```

---

## 4. Requisitos del Entorno (Toolchain)

Para compilar y emular el sistema operativo desde el código fuente se requieren las siguientes herramientas:

* **Ensamblador:** `NASM` (Netwide Assembler).
* **Compilador Cruzado:** `GCC` configurado como *cross-compiler* (`i686-elf-gcc` o `x86_64-elf-gcc`).
* **Enlazador y Automatización:** `GNU ld` (usando `linker.ld`) y `GNU Make`.
* **Emulación y Depuración:** `QEMU` (o `Bochs`) junto con `GDB`.

---

## 5. Compilación y Ejecución *(Próximamente)*

Una vez configurados el `Makefile` y el *Linker Script*, el flujo estándar de construcción y prueba en emulador será:

```bash
# Compilar bootloader y kernel
make

# Ejecutar la imagen resultante en QEMU
make run

# Limpiar archivos objeto y binarios temporales
make clean
```

---

## 6. Roadmap del Proyecto

* [x] Definición de identidad visual, minimalismo y arquitectura base (ASM + C).
* [x] Estudio teórico de las fases de arranque (BIOS → Bootloader → Kernel → User Space).
* [x] Estudio teórico del mapa de memoria física (`0x7C00`, `0xB8000`, RAM libre).
* [x] Estructura inicial del repositorio, `.gitignore` y estándares de código (`CONTRIBUTING.md`).
* [ ] Esquemas visuales de arquitectura y memoria.
* [ ] Configuración del entorno de compilación cruzada (`NASM` + `GCC cross-compiler` + `QEMU`).
* [ ] Implementación del Bootloader inicial desde `0x7C00`.
* [ ] Transición a Modo Protegido y ejecución de `kernel_main()` en C.
* [ ] Driver de pantalla VGA (`0xB8000`) y entrada de teclado (`IDT` / puerto `0x60`).
* [ ] Gestión de memoria (paginación y *heap*) y multitarea básica.
* [ ] Entorno gráfico minimalista con terminal persistente e integración nativa de IA.

---

## 7. Documentación Adicional

* Consulta [`CONTRIBUTING.md`](CONTRIBUTING.md) para conocer las convenciones de estilo en C y Ensamblador antes de escribir código.
* Revisa la carpeta [`docs/`](docs/) para profundizar en el mapa de memoria física, el arranque y el sistema de compilación.