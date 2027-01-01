#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/SoftObjectPath.h"
#include "GuardadoCasa.generated.h"

class AActor;

USTRUCT()
struct FPiezaGuardada
{
	GENERATED_BODY()

	UPROPERTY() FName Nombre;
	UPROPERTY() FName Clave;
	UPROPERTY() bool bAbierta = false;
	UPROPERTY() FString Traba;
};

USTRUCT()
struct FObjetoGuardado
{
	GENERATED_BODY()

	UPROPERTY() FName Nombre;
	UPROPERTY() FSoftClassPath Clase;
	UPROPERTY() FTransform Donde;
	/** Estaba sujeto: adentro de un cajón cerrado o colgado. */
	UPROPERTY() bool bFijo = false;
	/** Nombre del bolso que lo tenía adentro. */
	UPROPERTY() FName Dentro;
	/** Variables marcadas con UPROPERTY(SaveGame). */
	UPROPERTY() TArray<uint8> Datos;
};

/** Archivo de partida. */
UCLASS()
class MICASA_API UPartidaCasa : public USaveGame
{
	GENERATED_BODY()

public:
	/** Subir en uno al cambiar el formato y agregar el paso en Migrar. */
	static constexpr int32 VersionActual = 1;

	/** Lleva un archivo viejo al formato de hoy y corrige valores imposibles. false: es de una versión más nueva. */
	bool Migrar();

	/** Tiene que nacer en 0: Unreal no escribe lo que vale igual que de fábrica, y así un archivo sin número se reconoce. */
	UPROPERTY() int32 Version = 0;
	UPROPERTY() float Hora = 6.f;
	UPROPERTY() int32 Noche = 0;
	/** Un bit por térmica, en el orden de ECircuito. */
	UPROPERTY() uint8 Termicas = 0x1F;
	UPROPERTY() TArray<FName> Pruebas;
	UPROPERTY() TArray<FString> Cuaderno;
	/** Por nombre de jugador. El primero guardado es el anfitrión. */
	UPROPERTY() TMap<FString, float> Vidas;
	UPROPERTY() FString Anfitrion;
	UPROPERTY() TArray<FPiezaGuardada> Piezas;
	UPROPERTY() TArray<FObjetoGuardado> Objetos;
};

/** Guarda al amanecer, sólo en el servidor. Objetos sueltos: cualquier actor con la etiqueta "Guardar". */
UCLASS()
class MICASA_API UGuardadoCasa : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& Mundo) override;

	/** Hay una partida que se puede seguir. */
	static bool Hay();
	static void Borrar();

	bool Guardar();
	/** Aplica la partida guardada a este mundo, recién empezado. Los objetos vuelven a su lugar a los 2 segundos. */
	bool Cargar();

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type Tipo) const override;

private:
	static FString Ranura();
	static UPartidaCasa* Leer();
	void AlAmanecer(int32 Noche);
	void PonerObjetos();
	void PonerVidas();

	UPROPERTY(Transient) TObjectPtr<UPartidaCasa> Pendiente;
	FTimerHandle RelojVidas;
};
