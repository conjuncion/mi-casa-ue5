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

/** Los cuatro escalones de trato. No se muestran: se leen en la postura, la mirada, el trueque y la noche. */
enum class ETrato : uint8 { Roto, Desconfiado, Neutro, Cercano };

/** Lo que un vecino recuerda de un inquilino. */
USTRUCT()
struct MICASA_API FTratoVecino
{
	GENERATED_BODY()

	/** -100 a 100. Cada vecino lleva la cuenta de cada jugador por separado. */
	UPROPERTY(SaveGame) float Fama = 10.f;
	/** Hechos: me_amenazo, lleva_algo_de_la_casa, hizo_patota. Lo de hoy recién sale en la charla de mañana. */
	UPROPERTY(SaveGame) TArray<FName> Hechos;
	UPROPERTY(SaveGame) TArray<FName> DeHoy;
	/** Noche en que le fió. -1: no le debe nada. */
	UPROPERTY(SaveGame) int32 Deuda = -1;
	UPROPERTY(SaveGame) float SubioHoy = 0.f;
	/** Desconfiado: pide dos cosas por una. */
	UPROPERTY(SaveGame) bool bAdelanto = false;
	UPROPERTY(SaveGame) int32 Cubierto = 0;
	UPROPERTY(SaveGame) int32 NocheCubierto = -1;
};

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
	/** Por nombre de jugador. Sólo en el servidor. */
	UPROPERTY(SaveGame) TMap<FString, FTratoVecino> Tratos;
	UPROPERTY(SaveGame) int32 NocheClave = -1;
	UPROPERTY(SaveGame) int32 NochePatota = -1;
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Casa") TArray<FName> Tiene;
	UPROPERTY(SaveGame) bool bPreparado = false;
	UPROPERTY(SaveGame) bool bConto = false;
	UPROPERTY(SaveGame) bool bSinContestar = false;

	/* Para la animación, en cada máquina. */
	UPROPERTY(Transient) TMap<FName, TObjectPtr<UAnimSequence>> Animaciones;
	UAnimSequence* AnimacionDeAhora() const;
	float MiradaYaw = 0.f, MiradaPitch = 0.f;
	static ETrato Escalon(float Fama);

private:
	UFUNCTION() void OnRep_Afuera();
	void Charlar(APersonajeCasa* P, const FString& Frase);
	FTratoVecino& De(const APersonajeCasa* P);
	static FString Quienes(const APersonajeCasa* P);
	/** Insistir sin parar. Devuelve true si se cansó. */
	bool Cansar(const APersonajeCasa* P, float Cuanto);
	void Subir(const APersonajeCasa* P, float Cuanto);
	void Meterse(float Segundos);
	void Noche_(float Dt, AEstadoCasa* S);
	void Mirada_(float Dt, AEstadoCasa* S);
	FString Entregar(APersonajeCasa* P, bool bApretado = false);
	FString Nombre() const;
	void AlAmanecer(int32 Noche);
	void AlToque(int32 Noche);

	UPROPERTY(ReplicatedUsing = OnRep_Afuera) bool bAfuera = true;
	UPROPERTY(Replicated) bool bIlumina = false;
	UPROPERTY(Replicated) FVector ApuntaA = FVector::ZeroVector;
	UPROPERTY(Replicated) bool bHabla = false;
	/** A quién le clava la vista. Puede no ser con quien habla. */
	UPROPERTY(Replicated) TObjectPtr<APersonajeCasa> MiraA;
	/** Mirada fija: gira despacio y no la saca. */
	UPROPERTY(Replicated) bool bFijo = false;
	FVector Puesto = FVector::ZeroVector;
	/** Se cierra hasta mañana apenas termine de sostener la mirada. */
	float CierraEn = 0.f;
	UPROPERTY(Replicated) bool bCamina = false;
	UPROPERTY(SaveGame) bool bSalioAnoche = false;
	float Adentro = 0.f, Sostiene = 0.f, Linternazo = 0.f, Charlas = 0.f, Distrae = 0.f, Esquina = 0.f;
	int32 NocheSenal = -1, NocheDistrae = -1;
	TWeakObjectPtr<APersonajeCasa> HablaCon;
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
	UPROPERTY(ReplicatedUsing = Vestir, SaveGame) FString Cosa;
	/** Pone el modelo de la cosa, si ya está importado. */
	UFUNCTION() void Vestir();
	UPROPERTY(SaveGame) FString De;
	UPROPERTY(SaveGame) FName Clave;
};
