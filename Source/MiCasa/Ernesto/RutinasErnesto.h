#pragma once

#include "CoreMinimal.h"
#include "Nucleo/CasaTipos.h"

/** Una cosa para hacer: dónde se para, qué mira, cuánto tarda y con qué gesto. Centímetros. */
struct FTareaErnesto
{
	FName Clave;
	FVector En = FVector::ZeroVector;
	FVector Mira = FVector::ZeroVector;
	float Segundos = 5.f;
	FName Gesto;
	/** cm/s */
	float Vel = 75.f;
	bool bDia = false;
	bool bNoche = false;
	/** Después de buscar sólo vuelve a cosas tranquilas. */
	bool bTranquila = false;
};

/** Momento fijo de una noche. Noche 2 vale para la segunda y todas las que siguen. */
struct FEventoErnesto
{
	int32 Noche;
	float Hora;
	FName Que;
};

namespace RutinaErnesto
{
	MICASA_API TConstArrayView<FTareaErnesto> Tareas();
	MICASA_API TConstArrayView<FEventoErnesto> Eventos();
	MICASA_API const FTareaErnesto* Tarea(FName Clave);
	/** El evento corre desde su hora y hasta media hora después. */
	MICASA_API bool Toca(const FEventoErnesto& Ev, int32 Noche, float Hora);
	/** Qué puede hacer ahora. Si quedan dos o más cosas lejos de los jugadores, sólo ésas. Mira ambientes, no posiciones. */
	MICASA_API TArray<FName> Opciones(bool bNoche, int32 Noche, const TSet<ECuarto>& Ocupados, bool bTranquilas);
	/** Lugares donde busca cuando adivina. */
	MICASA_API TConstArrayView<FVector> Escondites();
}
