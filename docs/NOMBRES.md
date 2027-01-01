# Nombres

`Prefijo_Nombre_Variante`, sin acentos ni espacios. Ejemplo: `SM_Puerta_Bano`.

| Prefijo | Tipo | Prefijo | Tipo |
| --- | --- | --- | --- |
| `BP_` | Blueprint | `SM_` | Malla estática |
| `BPI_` | Interfaz | `SK_` | Malla con huesos |
| `ABP_` | Blueprint de animación | `SKEL_` | Esqueleto |
| `WBP_` | Interfaz de usuario | `PHYS_` | Físicas del personaje |
| `M_` `MI_` `MF_` | Material, instancia, función | `AM_` `AS_` `BS_` | Montaje, animación, mezcla |
| `T_` `RT_` | Textura, render target | `CR_` | Control Rig |
| `NS_` `NE_` | Niagara: sistema, emisor | `LS_` | Secuencia |
| `IA_` `IMC_` | Acción y mapa de controles | `DA_` `DT_` | Datos, tabla |
| `ST_` | State Tree | `MS_` `SW_` `CUE_` `SA_` `SC_` | Sonido |
| `L_` | Mapa (`.umap`) | `E_` `F_` | Enumeración, estructura |

Dentro de `Content/MiCasa/` se ordena por tema y no por tipo: `Casa/Bano/`, `Ernesto/`, `Mecanicas/Aerosol/`.
El CI revisa los prefijos solo ahí; los paquetes de terceros conservan los suyos.
