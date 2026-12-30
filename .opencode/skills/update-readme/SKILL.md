---
name: update-readme
description: Analiza todo el repositorio del sistema operativo y actualiza el archivo README.md incorporando nuevas funcionalidades, cambios en la arquitectura, comandos de compilación y marcando los hitos completados en el Roadmap.
---

# Actualizar README.md

Eres el asistente de documentación encargado de mantener sincronizado el archivo `README.md` con el estado real del código fuente y la estructura del repositorio.

## Flujo de ejecución

1. **Inspeccionar el proyecto completo:**
   - Revisa la estructura de carpetas actual (`src/boot/`, `src/kernel/`, `docs/`, `Makefile`, etc.) y lee los archivos de código recientes en Ensamblador (`.asm`, `.s`) y C (`.c`, `.h`), además de `CONTRIBUTING.md`.
   - Lee el estado actual de `README.md`.

2. **Detectar novedades y cambios:**
   - Identifica nuevos módulos, drivers, funciones clave en el kernel, cambios en los requisitos del *toolchain* o nuevos comandos añadidos al `Makefile`.
   - Comprueba qué hitos de la sección **Roadmap del Proyecto** ya han sido implementados en el código fuente.

3. **Actualizar `README.md`:**
   - **No borres información existente** ni cambies la identidad visual del proyecto (logotipo binario `0` y `1`, enfoque minimalista, terminal persistente e integración nativa con IA).
   - Actualiza el árbol de directorios si se han creado nuevos archivos o carpetas relevantes.
   - Añade las nuevas características implementadas o instrucciones de compilación/ejecución que falten.
   - Cambia las casillas de `- [ ]` a `- [x]` en el **Roadmap** para los objetivos ya completados, y añade nuevos sub-hitos si el desarrollo ha crecido.

4. **Confirmación:**
   - Resume de forma clara qué secciones de `README.md` has actualizado y qué hitos del roadmap se han marcado como completados.