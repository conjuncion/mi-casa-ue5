#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CieloCasa.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;

/** Sol, luna, cielo, niebla y exposición según la hora. La exposición es manual: nada salta al cruzar una puerta. */
UCLASS()
class MICASA_API ACieloCasa : public AActor
{
	GENERATED_BODY()

public:
	ACieloCasa();
	virtual void OnConstruction(const FTransform& T) override;
	virtual void Tick(float Dt) override;

	/** Aplica una hora. En el editor sirve para revisar la luz sin jugar. */
	UFUNCTION(BlueprintCallable, Category = "Casa") void AplicarHora(float Hora);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UDirectionalLightComponent> Sol;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UDirectionalLightComponent> Luna;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<USkyAtmosphereComponent> Atmosfera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<USkyLightComponent> Cielo;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UExponentialHeightFogComponent> Niebla;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UPostProcessComponent> Imagen;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa", meta = (ClampMin = "0", ClampMax = "24")) float HoraPrueba = 18.5f;
	/** Corrección de exposición adentro, en pasos, para el que esté mirando. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float PasosAdentro = 0.f;
	/** 0 despejado, 1 tormenta. Lo pone la lluvia. */
	float Nublado = 0.f;

private:
	float ExposicionActual = -100.f;
};
