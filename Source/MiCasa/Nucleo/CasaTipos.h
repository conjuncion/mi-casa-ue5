#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"
#include "CasaTipos.generated.h"

MICASA_API DECLARE_LOG_CATEGORY_EXTERN(LogMiCasa, Log, All);

/** Propiedades de los objetos. Las reacciones salen de combinarlas, no de casos sueltos. */
namespace CasaTags
{
	MICASA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Metal);
	MICASA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Inflamable);
	MICASA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Presion);
	MICASA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Mojado);
	MICASA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Pegajoso);
	MICASA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Conductor);
	MICASA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fusible);
	MICASA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Caliente);
	MICASA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Pesado);
	MICASA_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Congelado);
}

UENUM(BlueprintType)
enum class ECuarto : uint8 { Calle, Pieza, Living, Pasillo, Bano, Dormitorio, Cocina, Fondo, Patio, Garage };

/** Térmicas del tablero. General corta todo. */
UENUM(BlueprintType)
enum class ECircuito : uint8 { General, Luces, Tomas, Cocina, Bano, Ninguno };

/** Los cuatro estados de Ernesto. */
UENUM(BlueprintType)
enum class ENivelErnesto : uint8 { Calma, Duda, Busca, TeVio };

namespace Casa
{
	/** Ambiente al que pertenece un punto del mundo, según plano_v37.json. */
	MICASA_API ECuarto Cuarto(const FVector& P);
	MICASA_API FText NombreCuarto(ECuarto C);

	constexpr float HoraNoche = 20.6f;
	constexpr float HoraAmanecer = 6.f;
	constexpr float HoraToque = 22.f;
	constexpr float SegundosHoraDia = 20.f;
	constexpr float SegundosHoraNoche = 32.f;
}
