#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Nucleo/Interactuable.h"
#include "VisitaInicial.generated.h"

class APiezaMovil;
class UStaticMeshComponent;

DECLARE_MULTICAST_DELEGATE_ThreeParams(FAlLugar, FString /*Título*/, FString /*Detalle*/, float /*Segundos*/);

/** La llegada: Ernesto te recibe en la entrada y te muestra living, cocina, la puerta "hinchada" y tu pieza. */
UCLASS()
class MICASA_API AVisitaInicial : public AActor
{
	GENERATED_BODY()

public:
	AVisitaInicial();
	static AVisitaInicial* De(const UObject* Contexto);

	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void Empezar();
	/** Servidor. Termina la visita y deja a todos en la pieza. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void Saltear();
	/** Servidor. Alguien leyó el papel de las reglas. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void MarcarLeido() { bLeido = true; }
	UFUNCTION(NetMulticast, Reliable) void MostrarLugar(const FString& Titulo, const FString& Detalle, float Segundos);

	/** Para la pantalla de cada uno: título de lugar. */
	FAlLugar AlLugar;
	/** Qué hacer ahora. Vacío: nada que mostrar. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") FString Objetivo;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") bool bEnCurso = false;
	/** Arranca sola cuando entra el primer jugador, si todavía no pasó ninguna noche. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") bool bAutomatica = true;

private:
	bool AvanzarPaso(float Dt);
	void Decir(const TCHAR* Que);
	bool Siguen(const FVector& Punto, float Radio) const;
	void Ubicar(const FVector& Centro, float Yaw);
	void FundirTodos(bool bANegro, float Segundos);
	void Terminar();
	APiezaMovil* Puerta(FName Clave) const;

	int32 Paso = 0;
	float T = 0.f;
	float Espera = 0.f;
	bool bEntro = false;
	bool bPedido = false;
	bool bLeido = false;
	bool bTerminada = false;
	float Saltando = -1.f;
};

/** El papel pegado al lado de la puerta de tu pieza. */
UCLASS()
class MICASA_API AReglasCasa : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	AReglasCasa();
	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	/** Texto completo, para la hoja en pantalla. */
	UFUNCTION(BlueprintPure, Category = "Casa") static FText Texto();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UStaticMeshComponent> Malla;
};
