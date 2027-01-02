#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Mecanicas/Dormible.h"
#include "Nucleo/Interactuable.h"
#include "Ernesto.generated.h"

class USoundAttenuation;
class USoundBase;

/** El cuerpo de Ernesto. No corre ni grita. Decide ACabezaErnesto; acá queda lo que el cliente necesita para animarlo. */
UCLASS()
class MICASA_API AErnesto : public ACharacter, public IInteractuable, public IDormible
{
	GENERATED_BODY()

public:
	AErnesto();
	static AErnesto* De(const UObject* Contexto);

	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual FText TextoUsar_Implementation(const APersonajeCasa* Quien) const override;
	virtual bool PuedeUsar_Implementation(const APersonajeCasa* Quien) const override { return !bDormido && !bAdentro; }
	virtual void Usar_Implementation(APersonajeCasa* Quien) override;

	/** Servidor: queda dormido donde está (somnífero, golpe del auto). */
	virtual void Dormir_Implementation(float Segundos) override;
	/** Atajo para C++; desde Blueprint se usa el mensaje de la interfaz Dormible. */
	void Dormir(float Segundos) { Dormir_Implementation(Segundos); }
	/** Servidor: está del otro lado de la puerta del fondo; no se lo ve. */
	void PonerAdentro(bool b);
	/** Altura de los ojos, 155 cm sobre el piso. */
	FVector OjosErnesto() const;

	/** Sonido del lugar para todos. Si la clave no tiene sonido asignado, no pasa nada. */
	UFUNCTION(NetMulticast, Unreliable) void Sonar(FName Cual, FVector Donde, float Volumen);

	/** llave, pava, respira, golpe, arrastre, metal, paso, porton. Se cargan en BP_Ernesto. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") TMap<FName, TObjectPtr<USoundBase>> Sonidos;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Casa") TObjectPtr<USoundAttenuation> Atenuacion;

	/** Qué hace con las manos: fregar, revolver, oreja, diario… */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") FName Gesto;
	/** Punto del mundo que mira. Llega de golpe; los ojos y la cabeza van primero y el cuerpo después. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") FVector PuntoMira = FVector::ZeroVector;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") bool bSilbando = false;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") bool bDormido = false;
	UPROPERTY(ReplicatedUsing = OnRep_Adentro, BlueprintReadOnly, Category = "Casa") bool bAdentro = false;

	/** Para el AnimBP: giro de cabeza respecto del cuerpo, ya suavizado, en grados. */
	UPROPERTY(BlueprintReadOnly, Category = "Casa") float MiradaYaw = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Casa") float MiradaPitch = 0.f;

private:
	UFUNCTION() void OnRep_Adentro();
	float RestoSueno = 0.f;
};
