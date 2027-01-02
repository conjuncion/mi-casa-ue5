#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Nucleo/CasaTipos.h"
#include "EstadoCasa.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FAlCambiarMomento, int32 /*Noche*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FAlRuido, FVector /*Lugar*/, float /*Fuerza 0..1*/, AActor* /*Causa*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FAlDecir, FString /*Quién*/, FString /*Qué*/, float /*Segundos*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FAlCircuito, ECircuito);

/** Lo que es igual para todos: reloj, térmicas, ánimo de Ernesto, pruebas y frases. Decide el servidor. */
UCLASS()
class MICASA_API AEstadoCasa : public AGameStateBase
{
	GENERATED_BODY()

public:
	AEstadoCasa();
	static AEstadoCasa* De(const UObject* Contexto);

	virtual void Tick(float Dt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Hora del día, 0 a 24. En los clientes avanza sola entre una actualización y otra. */
	UFUNCTION(BlueprintPure, Category = "Casa") float Hora() const { return HoraLocal; }
	UFUNCTION(BlueprintPure, Category = "Casa") bool EsNoche() const { return HoraLocal >= Casa::HoraNoche || HoraLocal < Casa::HoraAmanecer; }
	UFUNCTION(BlueprintPure, Category = "Casa") bool HayToque() const { return HoraLocal >= Casa::HoraToque || HoraLocal < Casa::HoraAmanecer; }
	UFUNCTION(BlueprintPure, Category = "Casa") int32 GetNoche() const { return Noche; }
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void PonerHora(float Nueva, int32 NuevaNoche = -1);

	UFUNCTION(BlueprintPure, Category = "Casa") bool HayCorriente(ECircuito C) const;
	UFUNCTION(BlueprintPure, Category = "Casa") bool TermicaArriba(ECircuito C) const;
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void PonerTermica(ECircuito C, bool bArriba);

	/** Todo ruido del juego pasa por acá. Fuerza: 0,05 roce; 0,35 paso corriendo; 0,6 golpe; 1 explosión. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void Ruido(FVector Lugar, float Fuerza, AActor* Causa = nullptr);

	/** Subtítulo para todos. Quién vacío: pensamiento o narración. */
	UFUNCTION(NetMulticast, Reliable, BlueprintCallable, Category = "Casa") void Decir(const FString& Quien, const FString& Que, float Segundos);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Casa") void AnotarPrueba(FName Prueba, const FString& Texto);

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") ENivelErnesto NivelErnesto = ENivelErnesto::Calma;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") float AlertaErnesto = 0.f;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") TArray<FName> Pruebas;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Casa") TArray<FString> Cuaderno;
	/** 0 a 1. Cuánto anda mirando la cuadra. Por encima de la mitad están todos secos, aunque te quieran. */
	UPROPERTY(SaveGame) float AlertaBarrio = 0.f;
	void SubirBarrio(float Cuanto) { AlertaBarrio = FMath::Clamp(AlertaBarrio + Cuanto, 0.f, 1.f); }
	bool BarrioAtento() const { return AlertaBarrio > 0.5f; }
	/** El último al que se llevaron y nadie fue a buscar, y en qué noche. */
	UPROPERTY(SaveGame) FString Desaparecido;
	UPROPERTY(SaveGame) int32 NocheDesaparecido = -10;
	/** Última noche en que hubo un corto: queda olor y el barrio lo comenta. */
	UPROPERTY(SaveGame) int32 NocheHumo = -10;
	/** Cosas raras que ya pasaron hoy en la cuadra. Como mucho dos. */
	UPROPERTY(SaveGame) int32 RarezasHoy = 0;
	bool GastarRareza() { if (RarezasHoy >= 2) return false; ++RarezasHoy; return true; }
	/** El tiempo está corriendo rápido porque duermen todos. */
	bool Durmiendo() const { return Apuro > 1.5f; }
	/** Detiene el reloj (menú en solitario, pruebas). */
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "Casa") bool bRelojQuieto = false;

	FAlCambiarMomento AlAnochecer, AlToque, AlAmanecer;
	FAlRuido AlRuido;
	FAlDecir AlDecir;
	FAlCircuito AlCircuito;

private:
	UFUNCTION() void OnRep_Hora();
	UFUNCTION() void OnRep_Termicas(uint8 Antes);
	void Avanzar(float Horas);

	/** El jueves empieza a las seis y media de la tarde. */
	UPROPERTY(ReplicatedUsing = OnRep_Hora) float HoraServidor = 18.5f;
	UPROPERTY(Replicated) int32 Noche = 0;
	UPROPERTY(Replicated) float Apuro = 1.f;
	UPROPERTY(ReplicatedUsing = OnRep_Termicas) uint8 Termicas = 0x1F;
	float HoraLocal = 18.5f;
	float Publicar = 0.f;
};
