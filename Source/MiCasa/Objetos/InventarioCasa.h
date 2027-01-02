#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventarioCasa.generated.h"

class AObjetoCasa;
class APersonajeCasa;

/** Cuatro lugares. Lo elegido se ve en la mano; lo pesado no se guarda, se arrastra. Cambia sólo en el servidor. */
UCLASS()
class MICASA_API UInventarioCasa : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 Lugares = 4;
	/** Desde este peso no entra en la mano. */
	static constexpr float MasaArrastre = 12.f;

	UInventarioCasa();
	virtual void TickComponent(float Dt, ELevelTick Tipo, FActorComponentTickFunction* Esta) override;
	virtual void EndPlay(const EEndPlayReason::Type Razon) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void Agarrar(AObjetoCasa* O);
	/** Impulso en cm/s para algo liviano; lo pesado sale más lento. */
	void Soltar(float Impulso, FVector Dir);
	void Elegir(int32 i);
	void Combinar(AActor* Con);
	/** Lo saca del inventario sin decidir dónde queda. */
	bool Sacar(AObjetoCasa* O);

	int32 Elegido() const { return Mano; }
	AObjetoCasa* EnMano() const { return EnLugar(Mano); }
	AObjetoCasa* EnLugar(int32 i) const;
	AObjetoCasa* Arrastrando() const { return Arrastrado; }
	bool Tiene(const FString& Cual) const;
	/** Lo que haría G con lo que llevás y lo que mirás. Vacío: nada. */
	FText TextoCombinar(AActor* Con) const;

private:
	APersonajeCasa* Dueno() const;
	void Repartir();
	FVector LugarDeMano(const AObjetoCasa* O) const;
	void Tirar(float Dt);
	/** Lo apoya en lo que está mirando, derecho. false: no hay dónde. */
	bool Apoyar(AObjetoCasa* O);

	TWeakObjectPtr<AObjetoCasa> Ultimo;
	FVector Viene = FVector::ZeroVector;
	float Llega = 1.f;

	UPROPERTY(Replicated) TArray<TObjectPtr<AObjetoCasa>> Cosas;
	UPROPERTY(Replicated) TObjectPtr<AObjetoCasa> Arrastrado;
	UPROPERTY(Replicated) int32 Mano = 0;
};
