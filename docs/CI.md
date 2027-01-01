# CI y publicación

## Qué corre solo, gratis

| Flujo | Cuándo | Qué hace |
| --- | --- | --- |
| CI | Cada PR y `main` | Título, LFS, nombres, tamaños, formato y pruebas de las herramientas |
| Seguridad | Cada PR, `main` y los lunes | CodeQL sobre Python y los propios flujos |
| Etiquetas | Cada PR | Etiqueta según qué carpetas cambian |
| Publicar | Tag `v*` | Valida, compila si puede y publica la versión con sus notas |

## Compilar con Unreal

Las máquinas gratuitas de GitHub no alcanzan para el motor, así que compila **tu compu**. Hasta que la conectes, las versiones
se publican con notas y código, sin el juego empaquetado.

1. **Settings → Actions → Runners → New self-hosted runner → Windows** y seguí los pasos. Agregale la etiqueta `unreal`.
2. Si el motor no está en `C:\Program Files\Epic Games\UE_5.9`, definí `UE_ROOT` en la compu.
3. **Settings → Secrets and variables → Actions → Variables**: creá `UE_RUNNER` con valor `true`.

**Cuidado:** en un repo público, un runner propio nunca tiene que correr con PRs ajenos. Por eso `compilar.yml` solo se dispara
a mano o con un tag. No le agregues `pull_request`, y dejá activado **Require approval for all external contributors**.

## Para que siga siendo gratis

- Las máquinas estándar de GitHub no cuestan nada en repos públicos. Si el repo pasa a privado, hay tope mensual y las reglas dejan de aplicarse.
- Git LFS tiene 10 GiB gratis de espacio y 10 GiB de descarga por mes. El CI no baja LFS y avisa al llegar a 8 GiB.
- No cargues una tarjeta en GitHub: sin medio de pago, al llegar al tope se frena en vez de cobrarte.

## Probar sin subir

```bash
python Tools/verificar_repo.py
python -m unittest discover -s Tools/tests
```
