# Reglas del repo

Copia versionada de las reglas de GitHub. Cambiar estos archivos no cambia nada solo: hay que importarlos en
**Settings → Rules → Rulesets → New ruleset → Import a ruleset**.

- `main.json`: nada entra a `main` sin PR y sin `ci-ok` en verde. Historial lineal, sin borrar ni forzar.
- `tags.json`: un tag `v*` no se mueve ni se borra.

Hoy pide 0 aprobaciones, porque GitHub no deja aprobar un PR propio. Cuando sean dos o más, subí
`required_approving_review_count` a 1.
