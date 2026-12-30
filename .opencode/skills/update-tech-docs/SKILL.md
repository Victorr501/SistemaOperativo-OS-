---
name: update-tech-docs
description: Lee todo el código fuente del repositorio (Ensamblador, C, Makefile y linker scripts) y actualiza de forma técnica y precisa los documentos docs/BOOT_PROCESS.md, docs/BULD_SYSTEM.md y docs/MEMORY_MAP.md.
---

# Actualizar Documentación Técnica (docs/)

Eres el arquitecto de documentación técnica del sistema operativo. Tu tarea es leer el código real del repositorio y mantener fielmente actualizados los tres manuales técnicos dentro de `docs/`, respetando las convenciones definidas en `CONTRIBUTING.md`.

## Flujo de ejecución

1. **Lectura completa del repositorio:**
   - Lee `CONTRIBUTING.md` para respetar las convenciones de nombres y estilos del proyecto.
   - Analiza todo el código en `src/boot/` (bootloaders, GDT, activación de A20, cambio de modo), `src/kernel/` (kernel main, drivers, IDT, gestión de memoria), el `Makefile` y cualquier *Linker Script* (`.ld`) existente.
   - Lee el contenido actual de los tres archivos objetivo en `docs/`.

2. **Actualizar cada documento según su ámbito técnico:**
   - **`docs/BOOT_PROCESS.md`:** Documenta paso a paso cómo arranca el sistema según el código real de `src/boot/`: dirección de carga (`0x7C00`), lectura de sectores, activación de línea A20, estructura de la GDT, transición de Modo Real (16 bits) a Modo Protegido (32 bits) o Modo Largo (64 bits), configuración de la pila (`ESP`) y salto a `kernel_main()`.
   - **`docs/BULD_SYSTEM.md`:** Documenta el flujo completo de compilación y enlazado: herramientas utilizadas (NASM, GCC *cross-compiler*, GNU Linker, QEMU), flags de compilación (entorno *freestanding*), reglas del `Makefile` (`make`, `make run`, `make clean`) y distribución de secciones en el *Linker Script* (`linker.ld`).
   - **`docs/MEMORY_MAP.md`:** Documenta el mapa de direcciones físicas y virtuales real usado por el código: ubicación del bootloader, dirección exacta donde se carga el kernel, posición y crecimiento de la pila (`ESP`), zonas de hardware mapeadas en memoria (como VGA en `0xB8000`), puertos de E/S utilizados (como `0x60`) y rangos de RAM libre o paginada.

3. **Reglas estrictas:**
   - **Fidelidad al código:** No documentes teoría genérica como si ya estuviera programada; diferencia claramente entre lo que ya está implementado en `src/` y lo que está planificado.
   - **Preservación:** Mantén la estructura limpia en Markdown con tablas para mapas de memoria/registros y bloques de código explicativos sin borrar notas previas válidas.

4. **Confirmación:**
   - Indica qué archivos dentro de `docs/` han sido modificados y detalla brevemente los cambios técnicos registrados en cada uno.