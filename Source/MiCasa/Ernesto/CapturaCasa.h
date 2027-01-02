#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Nucleo/Interactuable.h"
#include "CapturaCasa.generated.h"

class APiezaMovil;
class UBoxComponent;
class UStaticMeshComponent;

/** La silla del fondo. Nunca un cartel de muerte: fundido, arrastre, sogas y alguien que viene a mirar. Admite varios a la vez. */
UCLASS()
class MICASA_API ACapturaCasa : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	ACapturaCasa();
	static ACapturaCasa* De(const UObject* Contexto);

	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Desatar a un compañero. */
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void Atrapar(APersonajeCasa* P);
	UFUNCTION(BlueprintPure, Category = "Casa") bool HayAtados() const { return Cuantos > 0; }
	/** Servidor: no queda nadie suelto. */
	bool TodosAtados() const;

	/** Un tirón de soga. Con calma (más de 430 ms desde el anterior) rinde más y casi no suena. */
	static void Tironear(float& Nudo, float& Ruido, double DesdeElAnterior);

	/** Servidor: funde la cámara de un jugador a negro, o la aclara. */
	static void Fundir(const APersonajeCasa* P, bool bANegro, float Segundos);
	/** Subtítulo que sólo lee ese jugador. */
	UFUNCTION(NetMulticast, Reliable) void DecirA(APersonajeCasa* P, const FString& Que, float Segundos);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UStaticMeshComponent> Silla;
	/** Zona que se mira para desatar. Sólo existe mientras haya alguien atado. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UBoxComponent> Zona;

private:
	enum class EMomento : uint8 { Arrastre, Atado, Silencio };
	struct FCautivo
	{
		TWeakObjectPtr<APersonajeCasa> P;
		FDelegateHandle Soga;
		EMomento Momento = EMomento::Arrastre;
		float T = 0.f;
		double UltimoTiron = -100.0;
		int32 Puesto = 0;
		bool bSentado = false;
		bool bMovio = false;
		bool bLinterna = false;
	};

	UFUNCTION() void OnRep_Cuantos();
	void AlTirar(APersonajeCasa* P, int32 Lado);
	void AlAmanecer(int32 Noche);
	void Sentar(FCautivo& C);
	void Soltar(APersonajeCasa* P, const FString& Texto);
	void Despertar(FCautivo C);
	void Sacar(APersonajeCasa* P);
	void TickVisita(float Dt);
	void TickRescate(float Dt);
	void MoverPuerta(bool bAbrir);
	FTransform Puesto(int32 i) const;
	FCautivo* Cautivo(const APersonajeCasa* P);
	APiezaMovil* PuertaFondo() const;
	void Anotar() { Cuantos = Cautivos.Num(); OnRep_Cuantos(); }

	UPROPERTY(ReplicatedUsing = OnRep_Cuantos) int32 Cuantos = 0;
	TArray<FCautivo> Cautivos;

	/** 0 espera, 1 viene caminando, 2 mira desde la puerta, 3 ya habló. */
	int32 PasoVisita = 0;
	float RelojVisita = 30.f;
	bool bAbrioVisita = false;
	FText TrabaFondo;

	TWeakObjectPtr<APersonajeCasa> Rescatista, Rescatado;
	float RelojRescate = 0.f;
};
