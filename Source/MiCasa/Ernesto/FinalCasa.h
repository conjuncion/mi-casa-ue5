#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Nucleo/Interactuable.h"
#include "FinalCasa.generated.h"

class UStaticMeshComponent;

/** El final: cuatro pruebas, una llamada antes de que oscurezca y un patrullero a las once. */
UCLASS()
class MICASA_API AFinalCasa : public AActor
{
	GENERATED_BODY()

public:
	AFinalCasa();
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	static AFinalCasa* De(const UObject* Contexto);

	static constexpr int32 PruebasNecesarias = 4;
	UFUNCTION(BlueprintPure, Category = "Casa") int32 CuantasPruebas() const;
	/** Servidor: ya se sabe que alcanza y que es de día. */
	void Llamar();
	UFUNCTION(BlueprintPure, Category = "Casa") bool EnCurso() const { return Paso > 0; }

	/** Ya se vio el final; se puede seguir en la casa. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") bool bTerminado = false;

private:
	int32 Paso = 0;
	float T = 0.f;
};

/** Teléfono público del kiosco. */
UCLASS()
class MICASA_API ATelefonoPublico : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	ATelefonoPublico();
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UStaticMeshComponent> Malla;
};
