#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EfectosCasa.generated.h"

class UFXSystemAsset;
class UMaterialInterface;
class UPointLightComponent;
class USoundBase;
class AObjetoCasa;

UENUM(BlueprintType)
enum class EEfectoCasa : uint8
{
	Golpe, Chispas, Corto, Humo, Explosion, Fuga, FugaPrendida, Rociar, Pintura, Lanzallamas, Polvo, Vertir, Agua, Escarcha, Quebrar,
	Fundir, Cinta, Soga, Clic, Error, Pitido, Handy, Cinta_Pasos, Cinta_Arrastre, Microondas, Vapor, VaporSomnifero, Tragar, Mate, Vidrio, Candado, Tabla
};

/** Único punto por donde salen efectos y sonidos de las mecánicas. Si falta el recurso no pasa nada. */
UCLASS()
class MICASA_API AEfectosCasa : public AActor
{
	GENERATED_BODY()

public:
	AEfectosCasa();

	UFUNCTION(NetMulticast, Unreliable) void Tocar(EEfectoCasa Cual, FVector_NetQuantize Lugar, FVector_NetQuantizeNormal Dir, float Escala);

	/** Cascade se lanza solo. Los Niagara se lanzan desde AlEfecto en el Blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") TMap<EEfectoCasa, TSoftObjectPtr<UFXSystemAsset>> Particulas;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") TMap<EEfectoCasa, TSoftObjectPtr<USoundBase>> Sonidos;

	UFUNCTION(BlueprintImplementableEvent, Category = "Casa")
	void AlEfecto(EEfectoCasa Cual, FVector Lugar, FVector Dir, float Escala, UFXSystemAsset* Recurso);
};

/** Una llama: lastima, calienta lo cercano, consume lo que arde y deja tizne. */
UCLASS()
class MICASA_API AFuegoCasa : public AActor
{
	GENERATED_BODY()

public:
	AFuegoCasa();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Razon) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Para colgar llamas y humo desde el Blueprint. Corre en todas las máquinas. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Casa") void AlPrender(float CuantoMide);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UPointLightComponent> Luz;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") TSoftObjectPtr<UMaterialInterface> Tizne;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") TSoftObjectPtr<UFXSystemAsset> Llamas;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") TSoftObjectPtr<USoundBase> Sonido;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") float Medida = 1.f;

	/** Servidor. */
	float Resta = 9.f;
	TWeakObjectPtr<AObjetoCasa> Quemando;

private:
	float ProximoDano = 0.f;
};
