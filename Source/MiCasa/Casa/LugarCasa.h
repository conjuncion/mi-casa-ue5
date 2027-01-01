#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Nucleo/Interactuable.h"
#include "Nucleo/PersonajeCasa.h"
#include "LugarCasa.generated.h"

class UBoxComponent;

/** Zona invisible sobre un mueble: sentarse, acostarse o esconderse. La cama propia sólo se usa acostado. */
UCLASS()
class MICASA_API ALugarCasa : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	ALugarCasa();
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UBoxComponent> Zona;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FText Texto;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") EPostura Postura = EPostura::Sentado;
	/** Dónde queda el centro del cuerpo, relativo al actor, y hacia dónde mira. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FVector Cuerpo = FVector(0.f, 0.f, 90.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Mira = 0.f;
};
