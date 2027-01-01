# Plan de migración

La versión web queda como referencia de diseño. Su código no se traduce línea por línea: se rehace con lo que ya trae Unreal.

| Versión | Meta | Termina cuando |
| --- | --- | --- |
| 0.1 | Base | El repo compila y el CI anda |
| 0.2 | La pieza | Una habitación con calidad final, caminar, abrir puertas y cajones |
| 0.3 | La casa | Todos los ambientes, luz, agua y tablero |
| 0.4 | Ernesto | Rutina, sentidos, búsqueda y captura |
| 0.5 | Mecánicas | Aerosol, cinta, cortocircuitos, microondas, horno y molde, copia de llaves |
| 0.6 | Cooperativo | Hasta 5 jugadores en red |
| 0.7 | Barrio | Cuadra, vecinos, auto y patineta |
| 0.8 | Tensión | Percepción alterada, sonido y noche completa |
| 1.0 | Salida | Una partida entera sin errores graves |

## Equivalencias

| Web | Unreal |
| --- | --- |
| Iluminación por cuarto | Lumen |
| Detalle según calidad | Nanite y niveles de detalle |
| Cabeza de Ernesto | State Tree y AI Perception |
| Objetos que se agarran y tiran | Física Chaos |
| Percepción alterada | Post Process Volume |
| Cooperativo | Replicación, pensada desde la 0.2 |
| Ajustes gráficos | Game User Settings |
