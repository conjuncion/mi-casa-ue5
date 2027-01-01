# 1. Base del repo

**Fecha:** 2027-01-01 · **Estado:** aceptada

## Contexto

El juego pasa de un único HTML a Unreal Engine 5. Hace falta un repo ordenado, sin pagar nada.

## Decisión

- **GitHub público**, porque en el plan gratuito las reglas de ramas y tags solo se aplican ahí.
- **Una sola rama larga, `main`**, con ramas cortas y *squash*. Es más simple que Git Flow para un equipo chico.
- **Git LFS con bloqueo** para mapas y assets, que no se pueden fusionar.
- **Versionado semántico** en `VERSION`, con tags `vX.Y.Z` que no se mueven.
- **Compilación en una PC propia**, porque el motor no entra en las máquinas gratuitas.
- **Todos los derechos reservados**, aunque el código esté a la vista.

## Consecuencias

El código es visible y no se pueden subir assets que prohíban redistribuirse. El límite práctico es LFS: 10 GiB.
