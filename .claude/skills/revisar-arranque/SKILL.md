---
name: revisar-arranque
description: Revisa el flujo de arranque y su coherencia con el kernel, el enlazado y la imagen del sistema.
---

# Revisar el arranque

1. Lee `src/boot/boot.asm`, `src/boot/kernel_entry.asm`, `src/kernel/kernel.c`, `linker.ld` y `Makefile`.
2. Sigue el recorrido desde la BIOS hasta `kernel_main` y comprueba los modos de ejecución, segmentos, pila y direcciones.
3. Comprueba que la carga de sectores, el tamaño del kernel y la imagen generada sean coherentes. Revisa también la firma del sector de arranque.
4. Si el entorno lo permite, compila con `make os-image.bin` y, cuando sea posible comprobar la pantalla, ejecuta `make run`. No ejecutes `make clean` automáticamente.
5. Resume los hallazgos con sus archivos y líneas, las comprobaciones realizadas y las que hayan quedado pendientes. No modifiques archivos salvo que el usuario lo solicite.
