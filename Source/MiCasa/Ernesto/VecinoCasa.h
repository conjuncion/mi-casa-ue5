#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Mecanicas/Dormible.h"
#include "Nucleo/Interactuable.h"
#include "VecinoCasa.generated.h"

class AEstadoCasa;
class AObjetoCasa;
class APersonajeCasa;
class UAnimSequence;
class UBoxComponent;
class UCapsuleComponent;
class USkeletalMeshComponent;
class USpotLightComponent;
class UStaticMeshComponent;

/**
 * Un vecino de la cuadra. De día está en su puerta: cambia cosas, fía, se deja apretar y cuenta.
 * De noche se mete adentro; con mala fama sale, te ilumina y le avisa a Ernesto. Decide el servidor.
 */
UCLASS()
class MICASA_API AVecinoCasa : public AActor, public IInteractuable, public IDormible
{
	GENERATED_BODY()

public:
	AVecinoCasa();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* P) const override;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* P) const override { return bAfuera; }
	virtual void Usar_Implementation(APersonajeCasa* P) override;
	virtual void Dormir_Implementation(float) override {}

	/** Servidor: le golpearon la puerta. */
	void Golpearon(APersonajeCasa* P);
	/** Servidor: no está más. Deja algo suyo en el cuarto del fondo. */
	void Ausentar();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UCapsuleComponent> Cuerpo;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<USkeletalMeshComponent> Malla;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<USpotLightComponent> Reflector;

	/** Mario, Ruben, Sergio, Osvaldo o Lucas: define lo que da, lo que quiere y lo que dice. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") FName Quien = TEXT("Mario");

	UPROPERTY(Replicated, SaveGame, BlueprintReadOnly, Category = "Casa") bool bAusente = false;
	/** -1 mala fama, 1 confianza. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Casa") float Fama = 0.1f;
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Casa") bool bResentido = false;
	/** Noche en que te fió. -1: no le debés nada. */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Casa") int32 Deuda = -1;
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Casa") TArray<FName> Tiene;
	UPROPERTY(SaveGame) bool bPreparado = false;
	UPROPERTY(SaveGame) bool bConto = false;
	UPROPERTY(SaveGame) bool bSinContestar = false;

	/* Para la animación, en cada máquina. */
	UPROPERTY(Transient) TMap<FName, TObjectPtr<UAnimSequence>> Animaciones;
	UAnimSequence* AnimacionDeAhora() const;
	float MiradaYaw = 0.f, MiradaPitch = 0.f;

private:
	UFUNCTION() void OnRep_Afuera();
	void Charlar(APersonajeCasa* P, const FString& Frase);
	void Subir(float Cuanto) { Fama = FMath::Clamp(Fama + Cuanto, -1.f, 1.f); }
	FString Entregar(APersonajeCasa* P);
	FString Nombre() const;
	void AlAmanecer(int32 Noche);

	UPROPERTY(ReplicatedUsing = OnRep_Afuera) bool bAfuera = true;
	UPROPERTY(Replicated) bool bIlumina = false;
	UPROPERTY(Replicated) FVector ApuntaA = FVector::ZeroVector;
	UPROPERTY(Replicated) bool bHabla = false;
	TWeakObjectPtr<APersonajeCasa> Apuntado;
	float Sospecha = 0.f, Vela = 0.f, Hablando = 0.f, YawBase = 0.f, Gesto = 0.f;
	FName GestoActual = TEXT("quieto");
	int32 NocheAviso = -1;
};

/** La puerta de la casa del vecino: se golpea. */
UCLASS()
class MICASA_API APuertaVecino : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	APuertaVecino();
	virtual FText TextoUsar_Implementation(const APersonajeCasa* P) const override { return INVTEXT("Golpear la puerta"); }
	virtual void Usar_Implementation(APersonajeCasa* P) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UBoxComponent> Caja;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casa") FName Vecino;

private:
	double Ultima = -10.0;
};

/** Algo de alguien que ya no está. Mirarlo es una prueba. */
UCLASS()
class MICASA_API APruebaCasa : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	APruebaCasa();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FText TextoUsar_Implementation(const APersonajeCasa* P) const override;
	virtual void Usar_Implementation(APersonajeCasa* P) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UStaticMeshComponent> Malla;
	UPROPERTY(Replicated, SaveGame) FString Cosa;
	UPROPERTY(SaveGame) FString De;
	UPROPERTY(SaveGame) FName Clave;
};
