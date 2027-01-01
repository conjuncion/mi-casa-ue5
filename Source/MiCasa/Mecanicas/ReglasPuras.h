#pragma once

#include "CoreMinimal.h"
#include "ReglasPuras.generated.h"

/** El mate, paso a paso. */
USTRUCT(BlueprintType)
struct MICASA_API FEstadoMate
{
	GENERATED_BODY()

	/** 0 vacío, 1 con yerba, 2 sacudido, 3 mojado, 4 con bombilla, 5 cebando. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Casa") uint8 Paso = 0;
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Casa") uint8 Cebadas = 0;
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Casa") bool bLleno = false;
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Casa") float Agua = 0.f;
};

/** Cuentas sin mundo ni actores: se prueban solas. */
namespace Reglas
{
	constexpr float Plomo = 327.f;
	constexpr float Gravedad = 980.f;

	inline float Templar(float T, bool bCalor, float Sube, float Baja, float Tope, float Dt)
	{
		return FMath::Clamp(T + (bCalor ? Sube : -Baja) * Dt, 20.f, FMath::Max(Tope, 20.f));
	}
	inline bool Fundido(float Porciones, float T) { return Porciones >= 1.f && T >= Plomo; }

	/** Con una polea sin roce: cm/s² con los que baja A. Negativo: sube. */
	inline float AceleracionPolea(float Ma, float Mb) { return Gravedad * (Ma - Mb) / FMath::Max(Ma + Mb, 0.01f); }
	/** Tensión de la soga, en kg·cm/s². */
	inline float TensionPolea(float Ma, float Mb) { return 2.f * Gravedad * Ma * Mb / FMath::Max(Ma + Mb, 0.01f); }

	/** Tecla de un teclado de 3 x 4. Derecha y Arriba van de -1 a 1 desde el centro. '<' borra, 0: afuera. */
	MICASA_API TCHAR TeclaEn(float Derecha, float Arriba);

	enum class ETeclado : uint8 { Sigue, Bien, Mal };
	MICASA_API ETeclado Teclear(const FString& Codigo, FString& Puesto, TCHAR Tecla);

	struct FPasoMate
	{
		FString Dice;
		float Vida = 0.f, Calma = 0.f, Dano = 0.f;
		/** Segundos que dura el gesto. */
		float Dura = 0.f;
		bool bAvanzo = false;
	};
	/** TempAgua negativa: no hay agua a mano. */
	MICASA_API FPasoMate AvanzarMate(FEstadoMate& M, float TempAgua);
}
