#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Tension/SinteCasa.h"
#include "PercepcionCasa.generated.h"

class APersonajeCasa;
class UAudioComponent;

/**
 * Lo que ve y oye el inquilino se altera con la cercanía, el estrés y el cansancio… y a veces porque sí.
 *
 * NO ES UN RADAR, a propósito: la distancia se lee cada tanto, con error de hasta un 40 %, se usa una lectura
 * más tarde, una de cada seis es inventada y la sensibilidad cambia sola. Nunca usar estos valores para informar.
 *
 * Va en APersonajeCasa y sólo trabaja para el jugador local. También fija el campo de visión y el grano elegidos.
 */
UCLASS()
class MICASA_API UPercepcionCasa : public UActorComponent
{
	GENERATED_BODY()

public:
	UPercepcionCasa();
	virtual void TickComponent(float Dt, ELevelTick Tipo, FActorComponentTickFunction* Funcion) override;
	virtual void EndPlay(const EEndPlayReason::Type Razon) override;

private:
	float LeerCercania(const APersonajeCasa& P, bool bNoche, int32 Nivel, float Dt);
	void Dudar(const APersonajeCasa& P, float Dt, bool bNoche, int32 Nivel, float Falsos);
	void Inventar(const APersonajeCasa& P, float Vol) const;
	void Oir(float Dt, float Oido);
	void Ver(APersonajeCasa& P, float Dt, float Vision) const;

	float Cerca = 0.f, Estres = 0.f, Cansancio = 0.f, Total = 0.f;
	float Sensible = 0.8f, MetaSensible = 0.8f, CambioSensible = 30.f;

	/** Lectura en uso y la que espera turno. */
	float Lectura = 0.f, EnEspera = 0.f, ProximaLectura = 2.f;

	/** Momento de duda en curso. */
	float ProximaDuda = 95.f, DudaT = -1.f, DudaDura = 0.f, DudaFuerza = 0.f, DudaCuando = 0.f, Duda = 0.f;
	bool bDudaSono = false;

	float Reloj = 0.f, Respiro = 2.f;
	bool bInhala = true;

	TSharedPtr<TArray<TUniquePtr<FCapaCasa>>, ESPMode::ThreadSafe> Capas;
	FCapaCasa* Zumbido = nullptr;
	FCapaCasa* Pitido = nullptr;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> Fondo;
	float Reintento = 0.f;
};
