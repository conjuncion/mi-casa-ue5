#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Nucleo/CasaTipos.h"
#include "Nucleo/Interactuable.h"
#include "LuzCasa.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/** Lámpara de verdad: depende de su llave y de la térmica. Un velador se prende tocándolo. */
UCLASS()
class MICASA_API ALuzCasa : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	ALuzCasa();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type R) override;
	virtual void OnConstruction(const FTransform& T) override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const override { return bTocable; }
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void Prender(bool b);
	UFUNCTION(BlueprintPure, Category = "Casa") bool EstaDando() const;
	/** Titila unos segundos: cortocircuito o tensión baja. */
	UFUNCTION(NetMulticast, Unreliable, BlueprintCallable, Category = "Casa") void Titilar(float Seg);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UStaticMeshComponent> Malla;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UPointLightComponent> Luz;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FText Nombre;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") ECuarto Cuarto = ECuarto::Pieza;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") ECircuito Circuito = ECircuito::Luces;
	/** Lúmenes reales: lámpara de techo 800, velador 300. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Lumenes = 800.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Kelvin = 2700.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Alcance = 700.f;
	/** true: se prende tocándola. false: la maneja la llave de la pared. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") bool bTocable = false;
	UPROPERTY(EditAnywhere, ReplicatedUsing = Actualizar, BlueprintReadOnly, Category = "Casa") bool bPrendida = true;

private:
	UFUNCTION() void Actualizar();
	FDelegateHandle Oyente;
	float Resto = 0.f;
};

/** Llave de pared: maneja las luces no tocables de su ambiente. */
UCLASS()
class MICASA_API ALlaveLuz : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	ALlaveLuz();
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UStaticMeshComponent> Malla;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") ECuarto Cuarto = ECuarto::Pieza;
};
