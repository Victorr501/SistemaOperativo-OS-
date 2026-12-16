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

## 4. Roadmap del Proyecto

* [x] Configuración de entorno
* [ ] Aprender C y Ensamblador
* [x] Entender cómo funciona un sistema operativo
* [x] Crear arranque del sistema operativo

---

## 5. Objetivos y versiones

* [ ] Version 1.0
   * [ ] Satlo a C (32 bits) + escribir en pantalla con colores
      * [ ] QEMU arranque sin reinicios en bucle (Triple Fault)
      * [ ] Se limpie la pantalla de los mensajes de SeaBIOS
      * [ ] Aparezca en la esquina superior izquierda el texto impreso desde C en 0xB8000 (y con el color que tú elijas), demostrando que ya estás en 32 bits y ejecutando tu kernel
   * [ ] Teclado completo + Shell con comandos en RAM(mkdir, touch, tree voláties)
   * [ ] Paginación + kmalloc + Disco duro real (archivos persistentes)
   * [ ] Driver de red + DHCP + ping a internet
   * [ ] DNS + TCP/HTTP básico + Sistema completo integrado