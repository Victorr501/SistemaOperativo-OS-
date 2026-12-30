---
name: planificar-version
description: Crea, actualiza o revisa el plan de una versión en dev/vX.Y/implementacion.md. Úsala siempre que el usuario pida un plan, quiera planificar una funcionalidad, pida implementar un plan existente o pregunte si una versión está completa.
---

# Planificar una versión

El plan de cada versión vive en `dev/vX.Y/implementacion.md`. Hay un único archivo por versión.

## 1. Identificar la versión

- Usa la que indique el usuario. Si no la indica, dedúcela de la rama actual (`git branch --show-current`; por ejemplo, `v-04` es `v0.4`).
- Si sigue sin estar clara, pregunta. No inventes el número.

## 2. Escribir el plan

1. Lee los objetivos de la versión en `README.md`, las reglas de capas de `CLAUDE.md` y el código afectado.
2. Si `implementacion.md` ya existe, léelo y actualízalo: conserva lo completado y las decisiones tomadas. No lo sobrescribas a ciegas.
3. Usa esta plantilla y elimina las secciones que no aporten nada:

```markdown
# vX.Y — Título

**Estado:** Pendiente de planificar | Planificado | En curso | Completado

## Objetivo
Qué podrá hacer el sistema al terminar.

## Alcance
Qué incluye y qué queda fuera.

## Diseño
Estructuras, funciones públicas (`.h`), capa a la que pertenecen y decisiones con su motivo.

## Archivos afectados
- `ruta/archivo.c`: qué cambia (nuevo o modificado).

## Pasos
- [ ] Paso concreto y comprobable.

## Verificación
- [ ] Prueba y resultado esperado.

## Pendiente y problemas conocidos
```

## 3. Revisar el plan

Antes de presentarlo, comprueba y corrige:

- Cada objetivo de la versión en `README.md` tiene al menos un paso y una prueba.
- Se respetan el flujo entre capas y la propiedad de cada recurso.
- Los archivos, funciones y direcciones citados existen o están marcados como nuevos.
- El `Makefile` compilará los archivos nuevos y el kernel seguirá cabiendo en los sectores que carga `boot.asm`.
- No se usa la biblioteca estándar.

Después, resume el plan en pocas líneas, indica las dudas abiertas y espera la aprobación del usuario antes de tocar código.

## 4. Implementar y cerrar

1. Con el plan aprobado, pon el estado en `En curso` y marca cada paso al terminarlo. Si cambia el diseño, actualiza el plan.
2. Al acabar, contrasta el plan con el código real, paso a paso, y ejecuta las pruebas posibles. Si se tocó el arranque, el enlazado o el tamaño del kernel, aplica también la skill `revisar-arranque`.
3. Marca solo lo comprobado. Anota en «Pendiente y problemas conocidos» lo que falte o no se haya podido probar.
4. Usa `Completado` solo si todos los pasos y pruebas están marcados.
