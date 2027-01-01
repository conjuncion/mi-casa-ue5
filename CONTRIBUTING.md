# Cómo se trabaja acá

## Preparar la compu (una sola vez)

1. Instalá Unreal Engine 5.9, Visual Studio con "Desarrollo de juegos con C++", Git y Git LFS.
2. `git lfs install`
3. `git clone https://github.com/conjuncion/mi-casa-ue5.git`
4. Abrí `MiCasa.uproject` y aceptá compilar.

## Cada cambio

1. Rama desde `main`: `feat/puertas`, `fix/luz-bano`.
2. Si vas a tocar un mapa o asset, bloquealo antes: `git lfs lock Content/MiCasa/Mapas/L_Casa.umap`. Al terminar, `git lfs unlock`.
3. Antes de subir: `python Tools/verificar_repo.py`
4. PR a `main`. Con `ci-ok` en verde, se fusiona con *squash*.

## Título del PR

`tipo(zona): qué cambia`. Ejemplo: `feat(ernesto): oye a través de la puerta`.

Tipos: `feat` `fix` `perf` `refactor` `art` `audio` `level` `docs` `test` `build` `ci` `chore` `revert`.
Un `!` antes de los dos puntos avisa que rompe algo, como las partidas guardadas.

## Sacar una versión

1. En una rama: `python Tools/preparar_version.py 0.2.0`
2. PR titulado `chore: versión 0.2.0` y fusionarlo.
3. `git switch main && git pull && git tag -a v0.2.0 -m "Mi Casa 0.2.0" && git push origin v0.2.0`

El tag dispara la publicación. Las previas van como `0.2.0-alpha.1`.
