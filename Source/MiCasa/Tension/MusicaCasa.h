#pragma once

#include "CoreMinimal.h"
#include "Nucleo/CasaTipos.h"
#include "Subsystems/WorldSubsystem.h"
#include "Tension/SinteCasa.h"
#include "MusicaCasa.generated.h"

class AEstadoCasa;
class UAudioComponent;

/**
 * Música en tres capas y el silbido de Ernesto. Se crea sola en cada mundo de juego; no hay que conectarla.
 * Notas, volúmenes y tiempos de v27-82tension. El nivel sale del estado replicado: a todos les dice lo mismo.
 */
UCLASS()
class MICASA_API UMusicaCasa : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Afuera) const override;
	virtual void Tick(float Dt) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override { return true; }

	/** El actor con la etiqueta "Ernesto". Con la etiqueta "Callado" no silba (habla, duerme, está afuera). */
	static AActor* Ernesto(const UObject* Contexto);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type Tipo) const override;

private:
	void AlCambiarNivel(int32 Antes, int32 Ahora);
	void Silbar(const AEstadoCasa& S, float Vol);

	TSharedPtr<TArray<TUniquePtr<FCapaCasa>>, ESPMode::ThreadSafe> Capas;
	FCapaCasa* Bajo = nullptr;
	FCapaCasa* Medio = nullptr;
	FCapaCasa* Agudo = nullptr;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> Musica;
	TWeakObjectPtr<UAudioComponent> Silbido;

	int32 NivelAntes = 0;
	float Reintento = 0.f;
	float Latido = 0.f;
	/** Turno de silbido ya usado. Los turnos salen del reloj del servidor: todos oyen el mismo. */
	int64 TurnoHecho = -1;
};
