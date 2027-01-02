#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "ModoCasa.generated.h"

class APersonajeCasa;

/** Partida de 1 a 5. */
UCLASS()
class MICASA_API AModoCasa : public AGameModeBase
{
	GENERATED_BODY()

public:
	AModoCasa();
	virtual void PreLogin(const FString& Opciones, const FString& Direccion, const FUniqueNetIdRepl& Id, FString& Error) override;

	UPROPERTY(EditDefaultsOnly, Category = "Casa") int32 MaximoJugadores = 5;
};

/** Pantalla mínima: punto, texto de lo que mirás, subtítulos, lo que llevás y el ojo. */
UCLASS()
class MICASA_API APantallaCasa : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;


private:
	void Centrado(const FString& T, float Y, float Escala, const FLinearColor& C);
	void DibujarDialogo(const APersonajeCasa& P, float K);
	void DibujarCarta(const struct FCartaCasa& C, float X, float Y, float W, float H, float K, bool bClara);
	FString Quien, Que;
	float Hasta = 0.f;
	float Ojo = 0.f;
};
