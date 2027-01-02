#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Nucleo/Interactuable.h"
#include "PiezaMovil.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EMovimiento : uint8 { Gira, Desliza };

/**
 * Todo lo que se abre: puertas, cajones, alacenas, heladera, tapas, ventanas.
 * El actor va en la bisagra (o en la posición cerrada); la malla cuelga de él.
 */
UCLASS()
class MICASA_API APiezaMovil : public AActor, public IInteractuable
{
	GENERATED_BODY()

public:
	APiezaMovil();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	/** Servidor. Devuelve false si está trabada. bSilencio: sin ruido para Ernesto. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") bool Abrir(bool bNueva, AActor* Quien = nullptr, bool bSilencio = false);
	UFUNCTION(BlueprintPure, Category = "Casa") bool EstaAbierta() const { return bAbierta; }
	UFUNCTION(BlueprintPure, Category = "Casa") float Apertura() const { return Avance; }
	/** Traba con un motivo. Vacío: destrabada. Tablas, llave, soldadura y hielo usan esto. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void Trabar(const FText& Motivo);
	UFUNCTION(BlueprintPure, Category = "Casa") bool EstaTrabada() const { return !MotivoTraba.IsEmpty(); }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<USceneComponent> Raiz;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<USceneComponent> Eje;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UStaticMeshComponent> Malla;
	/** Hueco del cajón: lo que cae adentro viaja con él. Extensión cero: no guarda nada. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Casa") TObjectPtr<UBoxComponent> Hueco;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FText Nombre;
	/** Identificador para Ernesto y el guardado: pieza, hall, dormi, cocina, calle, fondo… */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FName Clave;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") EMovimiento Movimiento = EMovimiento::Gira;
	/** Grados si gira. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Angulo = 95.f;
	/** Centímetros, en el espacio del actor, si desliza. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") FVector Recorrido = FVector(40.f, 0.f, 0.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Segundos = 0.7f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") float Ruido = 0.16f;
	/** Hoja gemela que se abre a la par. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") TObjectPtr<APiezaMovil> Pareja;
	UPROPERTY(EditAnywhere, ReplicatedUsing = OnRep_Abierta, BlueprintReadOnly, Category = "Casa") bool bAbierta = false;
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Casa") FText MotivoTraba;

private:
	UFUNCTION() void OnRep_Abierta();
	void Aplicar();
	void Cargar();
	void Descargar();
	bool Estorba(float Desde, float Hasta) const;
	void Sonar(bool bLlego) const;

	/** Luz de la heladera y del freezer: crece con la puerta. */
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> LuzAdentro;

	float Avance = 0.f;
};
