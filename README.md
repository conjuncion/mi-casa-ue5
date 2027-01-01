# Mi Casa

**El vecino guarda un secreto.** Terror psicológico cooperativo en primera persona, hasta 5 jugadores, en Unreal Engine 5.9.

[![CI](https://github.com/conjuncion/mi-casa-ue5/actions/workflows/ci.yml/badge.svg)](https://github.com/conjuncion/mi-casa-ue5/actions/workflows/ci.yml)

Le alquilás una pieza a Ernesto, en La Plata. Después de las diez, no conviene salir.

> **Estado:** recién empieza la migración desde la versión web. Todavía no hay nada jugable acá.

## Empezar

Necesitás Unreal Engine 5.9, Visual Studio con C++ para juegos y Git LFS.

```bash
git lfs install
git clone https://github.com/conjuncion/mi-casa-ue5.git
```

Después abrí `MiCasa.uproject`.

## Qué hay en cada lugar

| Carpeta | Contenido |
| --- | --- |
| `Source/` | Código C++ |
| `Content/MiCasa/` | Contenido propio |
| `Content/ThirdParty/` | Contenido de terceros, con licencia anotada |
| `Config/` | Configuración del proyecto |
| `Tools/` | Controles, versiones y empaquetado |
| `docs/` | Plan, nombres, assets, CI y decisiones |

## Leer más

- [Cómo se trabaja](CONTRIBUTING.md)
- [Plan de migración](docs/MIGRACION.md)
- [CI y publicación](docs/CI.md)
- [Cambios por versión](CHANGELOG.md)

## Licencia

Todos los derechos reservados. Ver [LICENSE](LICENSE) y [docs/ASSETS.md](docs/ASSETS.md).
