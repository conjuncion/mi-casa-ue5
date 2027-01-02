#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CuadraCasa.generated.h"

class APersonajeCasa;
class UAudioComponent;
class UInstancedStaticMeshComponent;
class UDecalComponent;
class UDirectionalLightComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
struct FCapaCasa;

/** Hojas de la vereda, huellas y lluvia. El servidor sólo decide si llueve; lo demás es para ver y corre en cada máquina. */
UCLASS()
class MICASA_API ACuadraCasa : public AActor
{
	GENERATED_BODY()

public:
	ACuadraCasa();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Razon) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UInstancedStaticMeshComponent> Hojas;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UInstancedStaticMeshComponent> Barro;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UInstancedStaticMeshComponent> Agua;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UInstancedStaticMeshComponent> Gotas;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UInstancedStaticMeshComponent> Charcos;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UInstancedStaticMeshComponent> Salpica;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") int32 CuantasHojas = 420;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") int32 CuantasGotas = 2400;
	/** Noches de cada cien en que llueve. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") int32 Chance = 45;
	/** Cuánto llueve ahora, 0 a 1. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") float Lluvia = 0.f;
	/** Agua juntada en el piso, 0 a 1: crece mientras llueve y se seca despacio. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") float Mojado = 0.f;

private:
	struct FHoja { FVector P, V = FVector::ZeroVector; float Giro = 0.f, Vuelco = 0.f, Talle = 1.f, Piso = 0.f; bool bQuieta = true, bApoyada = true; };
	struct FPie { FVector Antes; float Acumulado = 0.f, Barro = 0.f, Agua = 0.f; int32 Lado = 1; };
	struct FGota { FVector P; float Techo = -1.e6f; };

	void TickHojas(float Dt);
	void TickHuellas(float Dt);
	void TickGotas(float Dt);
	void TickCharcos(float Dt);
	void BuscarCharcos();
	void TickTormenta(float Dt);
	UFUNCTION(NetMulticast, Unreliable) void Rayo(float Lejos);
	/** Cortinas de agua alrededor del que mira: dan la cantidad que las gotas sueltas no pueden. */
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Telones;
	/** Piso mojado: oscurece y da brillo a la calle, la vereda y el patio. */
	UPROPERTY(Transient) TArray<TObjectPtr<UDecalComponent>> Brillos;
	UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Espejos;
	UPROPERTY(Transient) TObjectPtr<UDirectionalLightComponent> Refucilo;
	float RelojRayo = 12.f, Destello = 0.f, Trueno = 0.f, LejosRayo = 0.f, Cubierto = 0.f;
	FCapaCasa* Chapa = nullptr;
	void Pisar(UInstancedStaticMeshComponent* En, int32& Cual, const FVector& P, float Yaw, int32 Lado);
	float TechoEn(double X, double Y) const;
	bool DuchaPrendida();

	TArray<FHoja> L;
	TMap<TWeakObjectPtr<APersonajeCasa>, FPie> Pies;
	TArray<FGota> G;
	struct FCharco { FVector P; float Giro = 0.f, Talle = 1.f, Desde = 0.f; };
	TArray<FCharco> Lugares;
	struct FSalpico { FVector P; float Vida = 1.f; };
	TArray<FSalpico> Salpicos;
	int32 SigueSalpico = 0;
	float RelojCharcos = 0.f, MojadoVisto = -1.f;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Espejo;
	TArray<float> VidaAgua;
	int32 SigueBarro = 0, SigueAgua = 0;
	float Rafaga = 3.f, Viento = 0.f;
	float MetaLluvia = 0.f, CambiaLluvia = 0.f;
	int32 NocheVista = -1;
	float RelojDucha = 0.f;
	bool bDucha = false;
	TSharedPtr<TArray<TUniquePtr<FCapaCasa>>, ESPMode::ThreadSafe> Capas;
	FCapaCasa* Ruido = nullptr;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> Sonido;
};
