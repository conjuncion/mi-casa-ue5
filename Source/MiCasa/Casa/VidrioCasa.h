#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Nucleo/Interactuable.h"
#include "VidrioCasa.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

/** Un paño de vidrio que se rompe de un objetazo o golpeándolo con algo pesado. Decide el servidor; los pedazos los mueve cada máquina. */
UCLASS()
class MICASA_API AVidrioCasa : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	AVidrioCasa();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	/** Servidor. Golpe: dónde y para qué lado, en cm/s. */
	void Romper(const FVector& Donde, const FVector& Golpe, AActor* Quien);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UStaticMeshComponent> Malla;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UInstancedStaticMeshComponent> Pedazos;
	UPROPERTY(ReplicatedUsing = OnRep_Roto, SaveGame, BlueprintReadOnly, Category = "Casa") bool bRoto = false;

private:
	struct FPedazo { FVector P, V, W; FQuat Q; FVector Escala; bool bQuieto = false; };
	UFUNCTION() void OnRep_Roto();
	UFUNCTION() void AlGolpear(UPrimitiveComponent* Propio, AActor* Otro, UPrimitiveComponent* OtroCuerpo, FVector Impulso, const FHitResult& Golpe);
	void Desparramar(bool bYaEstaba);

	UPROPERTY(Replicated) FVector_NetQuantize Punto;
	UPROPERTY(Replicated) FVector_NetQuantize Fuerza;
	TArray<FPedazo> L;
	float Pisada = 0.f;
};
